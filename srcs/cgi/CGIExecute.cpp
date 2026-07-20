#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>
#include <cstdlib>
#include <cerrno>
#include <ctime>

#include "../../includes/utils/utils.hpp"
#include "../../includes/cgi/CGIError.hpp"
#include "../../includes/cgi/CGIHandler.hpp"
#include "../../includes/constants/CgiConstants.hpp"
#include "../../includes/http/Request.hpp"
#include "../../includes/config/directives/Location.hpp"

/**
 * @brief Sets a file descriptor to nonblocking mode.
 *
 * @param fd File descriptor to update.
 *
 * @throws CGIError if fcntl fails.
 */
static void setNonBlockingFd(int fd)
{
    int flags = fcntl(fd, F_GETFL, 0);

    if (flags == status::FAILURE)
    {
        throw CGIError(
            CGIError::INTERNAL_ERROR,
            HTTP_INTERNAL_SERVER_ERROR,
            "fcntl(F_GETFL) failed for CGI pipe"
        );
    }

    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) == status::FAILURE)
    {
        throw CGIError(
            CGIError::INTERNAL_ERROR,
            HTTP_INTERNAL_SERVER_ERROR,
            "fcntl(F_SETFL) failed for CGI pipe"
        );
    }
}

/**
 * @brief Starts CGI execution in asynchronous pipe mode.
 *
 * Prepares script metadata, creates pipes, forks the process, and configures
 * parent-side descriptors for epoll-driven input and output.
 */
void CGIHandler::startAsync()
{
    setupScriptPath();
    validateScriptPath();
    buildEnvVariables();
    buildArgv();
    createPipes();

    try
    {
        forkProcess();

        if (cgiPid_ == 0) executeChildProcess();

        setupAsyncParentPipes();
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

/**
 * @brief Executes the CGI program in the child process.
 *
 * Redirects stdin/stdout to CGI pipes, silences stderr, and replaces the child
 * process image with the configured interpreter.
 */
void CGIHandler::executeChildProcess()
{
    const char * blackHole = "/dev/null";
    int devNullFd = open(blackHole, O_WRONLY);

    if (dup2(inputPipe_[pipe_io::READ_END], STDIN_FILENO) == status::FAILURE)
        std::exit(EXIT_FAILURE);
    if (dup2(outputPipe_[pipe_io::WRITE_END], STDOUT_FILENO) == status::FAILURE)
        std::exit(EXIT_FAILURE);
    if (devNullFd >= 0)
    {
        if (dup2(devNullFd, STDERR_FILENO) == status::FAILURE)
            std::exit(EXIT_FAILURE);
        close(devNullFd);
    }

    closePipes();
    execve(argv_[0], argv_, envp_);
    std::exit(EXIT_FAILURE);
}

/**
 * @brief Closes child-side pipe ends and prepares parent descriptors.
 */
void CGIHandler::setupAsyncParentPipes()
{
    closeFd(inputPipe_[pipe_io::READ_END]);
    closeFd(outputPipe_[pipe_io::WRITE_END]);

    setNonBlockingFd(inputPipe_[pipe_io::WRITE_END]);
    setNonBlockingFd(outputPipe_[pipe_io::READ_END]);

    bodyWritten_ = 0;
    inputClosed_ = !(request_ && request_->hasBody());
    outputClosed_ = false;
    childExited_ = false;
    childStatus_ = 0;
    startedAt_ = std::time(NULL);
}

/**
 * @brief Writes request body data to the CGI stdin pipe.
 *
 * @return true when the CGI input pipe is closed.
 */
