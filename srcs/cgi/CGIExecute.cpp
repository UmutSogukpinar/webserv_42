#include <unistd.h>
#include <sys/wait.h>
#include <cstdlib>

#include "../../includes/utils/utils.hpp"
#include "../../includes/cgi/CGIError.hpp"
#include "../../includes/cgi/CGIHandler.hpp"
#include "../../includes/http/Request.hpp"
#include "../../includes/config/directives/Location.hpp"
#include "../../includes/utils/utils.hpp"

/**
 * @brief   Executes the CGI script based on
 *          the current configuration and request.
 *
 * This method creates the necessary pipes,
 * forks a child process, and executes
 * the CGI script in the child process.
 * The parent process handles the communication
 * with the CGI script through the pipes.
 *
 * @throws CGIError if there is an error during
 * the setup or execution process.
 */
void CGIHandler::executeScript()
{
    createPipes();

    try
    {
        forkProcess();

        if (cgiPid_ == 0) executeChildProcess();

        handleParentProcess();
    }
    catch (...)
    {
        freeResources();
        closePipes();
        throw ;
    }
    
}

/**
 * @brief Creates the pipes required for CGI input and output communication.
 *
 * This function creates two pipes:
 * - inputPipe_  : used by the parent process to write request body data
 *                 to the CGI process stdin.
 * - outputPipe_ : used by the CGI process to write response data
 *                 back to the parent process.
 *
 * If creating the input pipe fails, a CGIError is thrown immediately.
 * If creating the output pipe fails, the already-created input pipe is closed
 * before throwing a CGIError to prevent file descriptor leaks.
 *
 * @throws CGIError if either pipe creation fails.
 */
void CGIHandler::createPipes()
{
    if (pipe(inputPipe_) == status::FAILURE)
    {
        throw CGIError(
            CGIError::PIPE_FAILED,
            HTTP_INTERNAL_SERVER_ERROR,
            "Failed to create CGI input pipe"
        );
    }

    if (pipe(outputPipe_) == status::FAILURE)
    {
        closePipe(inputPipe_);

        throw CGIError(
            CGIError::PIPE_FAILED,
            HTTP_INTERNAL_SERVER_ERROR,
            "Failed to create CGI output pipe"
        );
    }
}

/**
 * @brief Forks the current process to create a CGI child process.
 *
 * If fork() fails, all opened CGI pipes are closed before throwing a CGIError
 * to prevent file descriptor leaks.
 *
 * @throws CGIError if the process cannot be forked.
 */
void CGIHandler::forkProcess()
{
    cgiPid_ = fork();

    if (cgiPid_ == status::FAILURE)
    {
        closePipes();

        throw CGIError(
            CGIError::FORK_FAILED,
            HTTP_INTERNAL_SERVER_ERROR,
            "Failed to fork CGI process"
        );
    }
}

void CGIHandler::executeChildProcess()
{
    if (dup2(inputPipe_[pipe_io::READ_END], STDIN_FILENO) == status::FAILURE)
        std::exit(EXIT_FAILURE);
    if (dup2(outputPipe_[pipe_io::WRITE_END], STDOUT_FILENO) == status::FAILURE)
        std::exit(EXIT_FAILURE);
    if (dup2(outputPipe_[pipe_io::WRITE_END], STDERR_FILENO) == status::FAILURE)
        std::exit(EXIT_FAILURE);

    closePipes();
    execve(argv_[0], argv_, envp_);
    std::exit(EXIT_FAILURE);
}

void CGIHandler::handleParentProcess()
{
    closePipe(&inputPipe_[pipe_io::READ_END]);
    closePipe(&outputPipe_[pipe_io::WRITE_END]);

    writeRequestBodyToCgi(inputPipe_[pipe_io::WRITE_END]);
    closePipe(&inputPipe_[pipe_io::WRITE_END]);

    output_ = readAllFromFd(outputPipe_[pipe_io::READ_END]);
    closePipe(&outputPipe_[pipe_io::READ_END]);

    waitForCgiProcess();
}

// ======================= Parent process utils =======================

/**
 * @brief Writes the HTTP request body to the CGI process.
 * 
 * @param fd The file descriptor connected to the CGI process's stdin.
 * @throws CGIError if writing to the pipe fails.
 */
void CGIHandler::writeRequestBodyToCgi(int fd)
{
    if (!request_ || !request_->hasBody()) return;

    const std::string& body = request_->getBody();
    std::size_t bytesWritten = 0;
    std::size_t totalBytes = body.size();

    while (bytesWritten < totalBytes)
    {
        ssize_t result = write(fd, body.c_str() + bytesWritten,
                            totalBytes - bytesWritten);
        
        if (result == status::FAILURE)
        {
            throw CGIError(
                CGIError::INTERNAL_ERROR,
                HTTP_INTERNAL_SERVER_ERROR,
                "Failed to write request body to CGI pipe"
            );
        }
        bytesWritten += result;
    }
}


/**
 * @brief Reads all available data from the given file descriptor.
 * 
 * @param fd The file descriptor connected to the CGI process's stdout.
 * @return A string containing the entire CGI output.
 * @throws CGIError if reading from the pipe fails.
 */
std::string CGIHandler::readAllFromFd(int fd)
{
    std::string result;
    char buffer[BUFFER_SIZE];
    ssize_t bytesRead;

    while ((bytesRead = read(fd, buffer, sizeof(buffer))) > 0)
    {
        result.append(buffer, bytesRead);
        validateBodySize(result);
    }

    if (bytesRead == status::FAILURE)
    {
        throw CGIError(
            CGIError::INTERNAL_ERROR,
            HTTP_INTERNAL_SERVER_ERROR,
            "Failed to read CGI output from pipe"
        );
    }

    return (result);
}

/**
 * @brief   Waits for the CGI child process to terminate
 *          and checks its exit status.
 * 
 * @throws  CGIError if waitpid fails,
 *          if the script exits with a non-zero status,
 *          or if the script is terminated by a signal.
 */
void CGIHandler::waitForCgiProcess()
{
    int wstatus;
    pid_t waitResult = waitpid(cgiPid_, &wstatus, 0);

    if (waitResult == status::FAILURE)
    {
        throw CGIError(
            CGIError::INTERNAL_ERROR,
            HTTP_INTERNAL_SERVER_ERROR,
            "waitpid failed while waiting for CGI process"
        );
    }

    if (WIFEXITED(wstatus))
    {
        int exitCode = WEXITSTATUS(wstatus);
        if (exitCode != status::SUCCESS)
        {
            throw CGIError(
                CGIError::SCRIPT_FAILED,
                HTTP_BAD_GATEWAY,
                "CGI script exited with non-zero status"
            );
        }
    }
    else if (WIFSIGNALED(wstatus))
    {
        throw CGIError(
            CGIError::SCRIPT_FAILED,
            HTTP_BAD_GATEWAY,
            "CGI script was terminated by a signal"
        );
    }
}

/**
 * @brief Validates the size of the CGI output body.
 *
 * @param body CGI output body to validate.
 *
 * @throws CGIError If the CGI output exceeds the allowed size limit.
 */

void CGIHandler::validateBodySize(const std::string& body)
{
    const size_t MAX_CGI_OUTPUT_SIZE = 10 * 1024 * 1024; // 10 MB

    if (body.size() > MAX_CGI_OUTPUT_SIZE)
    {
        throw CGIError(
            CGIError::INTERNAL_ERROR,
            HTTP_BAD_GATEWAY,
            "CGI output exceeds maximum allowed size"
        );
    }
}
