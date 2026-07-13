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
    int devNullFd = open("/dev/null", O_WRONLY);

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
bool CGIHandler::writeInput()
{
    immediateIoWork_ = false;
    if (inputClosed_) return (true);

    checkTimeout();

    const std::string& body = request_->getBody();
    const std::size_t remaining = body.size() - bodyWritten_;
    const std::size_t maxWrite = 64 * 1024;
    const std::size_t writeSize = remaining < maxWrite ? remaining : maxWrite;
    bool pipeBroken = false;
    ssize_t written = write(
        inputPipe_[pipe_io::WRITE_END],
        body.c_str() + bodyWritten_,
        writeSize
    );

    if (written > 0)
    {
        bodyWritten_ += static_cast<std::size_t>(written);
        immediateIoWork_ = (bodyWritten_ < body.size());
    }
    else if (written == status::FAILURE)
    {
        if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)
            return (false);
        if (errno == EPIPE)
            pipeBroken = true;
        else
        {
            throw CGIError(
                CGIError::INTERNAL_ERROR,
                HTTP_INTERNAL_SERVER_ERROR,
                "Failed to write request body to CGI pipe"
            );
        }
    }

    if (bodyWritten_ >= body.size() || pipeBroken)
        closeInput();

    return (inputClosed_);
}

/**
 * @brief Reads available CGI stdout data.
 *
 * @return true when CGI output has reached EOF.
 */
bool CGIHandler::readOutput()
{
    immediateIoWork_ = false;
    if (outputClosed_) return (true);

    checkTimeout();

    int reads = 0;

    while (reads < cgi::MAX_READS_PER_EVENT)
    {
        char buffer[BUFFER_SIZE];
        ssize_t bytesRead = read(
            outputPipe_[pipe_io::READ_END],
            buffer,
            sizeof(buffer)
        );

        if (bytesRead > 0)
        {
            ++reads;
            output_.append(buffer, bytesRead);
            validateBodySize(output_);
            continue;
        }

        if (bytesRead == 0)
        {
            outputClosed_ = true;
            break ;
        }

        if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)
            break ;

        throw CGIError(
            CGIError::INTERNAL_ERROR,
            HTTP_INTERNAL_SERVER_ERROR,
            "Failed to read CGI output from pipe"
        );
    }

    if (reads == cgi::MAX_READS_PER_EVENT && !outputClosed_)
        immediateIoWork_ = true;

    return (outputClosed_);
}

/**
 * @brief Polls the CGI child process exit status.
 *
 * @return true once the child has exited.
 *
 * @throws CGIError if waitpid fails.
 */
bool CGIHandler::checkProcessExit()
{
    if (childExited_) return (true);

    pid_t result = waitpid(cgiPid_, &childStatus_, WNOHANG);
    if (result == 0) return (false);

    if (result == cgiPid_)
    {
        childExited_ = true;
        return (true);
    }

    if (errno == EINTR) return (false);

    throw CGIError(
        CGIError::INTERNAL_ERROR,
        HTTP_INTERNAL_SERVER_ERROR,
        "waitpid failed while polling CGI process"
    );
}

/**
 * @brief Checks whether CGI I/O and child execution are complete.
 *
 * @return true when output is closed and the child has exited successfully.
 */
bool CGIHandler::isComplete()
{
    checkTimeout();
    checkProcessExit();
    if (!outputClosed_ || !childExited_) return (false);

    validateExitStatus();
    return (true);
}

/**
 * @brief Raises a CGI timeout error if the process exceeded its limit.
 */
void CGIHandler::enforceTimeout()
{
    checkTimeout();
}

/**
 * @brief Validates the CGI child exit status.
 *
 * @throws CGIError when the script exits unsuccessfully or by signal.
 */
void CGIHandler::validateExitStatus() const
{
    if (WIFEXITED(childStatus_))
    {
        if (WEXITSTATUS(childStatus_) == status::SUCCESS) return ;

        throw CGIError(
            CGIError::SCRIPT_FAILED,
            HTTP_BAD_GATEWAY,
            "CGI script exited with non-zero status"
        );
    }

    if (WIFSIGNALED(childStatus_))
    {
        throw CGIError(
            CGIError::SCRIPT_FAILED,
            HTTP_BAD_GATEWAY,
            "CGI script was terminated by a signal"
        );
    }
}

/**
 * @brief Kills and fails a CGI process that exceeded the timeout.
 *
 * @throws CGIError when the timeout is reached.
 */
void CGIHandler::checkTimeout()
{
    if (childExited_ || startedAt_ == 0) return ;

    if (std::time(NULL) - startedAt_ <= cgi::TIMEOUT_SECONDS) return ;

    kill(cgiPid_, SIGKILL);
    waitpid(cgiPid_, &childStatus_, 0);
    childExited_ = true;
    closeInput();
    closeOutput();

    throw CGIError(
        CGIError::SCRIPT_FAILED,
        HTTP_GATEWAY_TIMEOUT,
        "CGI script timed out"
    );
}

/**
 * @brief Checks whether the CGI stdin pipe is closed.
 *
 * @return true if input is closed.
 */
bool CGIHandler::isInputClosed() const
{
    return (inputClosed_);
}

/**
 * @brief Checks whether the CGI stdout pipe is closed.
 *
 * @return true if output is closed.
 */
bool CGIHandler::isOutputClosed() const
{
    return (outputClosed_);
}

/**
 * @brief Checks whether CGI I/O can continue without another epoll event.
 *
 * @return true when an I/O quota stopped otherwise-progressing work.
 */
bool CGIHandler::hasImmediateIoWork() const
{
    return (immediateIoWork_);
}

/**
 * @brief Returns the parent-side CGI input descriptor.
 *
 * @return Descriptor used to write to CGI stdin.
 */
int CGIHandler::getInputFd() const
{
    return (inputPipe_[pipe_io::WRITE_END]);
}

/**
 * @brief Returns the parent-side CGI output descriptor.
 *
 * @return Descriptor used to read CGI stdout.
 */
int CGIHandler::getOutputFd() const
{
    return (outputPipe_[pipe_io::READ_END]);
}

/**
 * @brief Marks the CGI input pipe as closed.
 */
void CGIHandler::closeInput()
{
    inputClosed_ = true;
    inputPipe_[pipe_io::WRITE_END] = fd::INVALID_FD;
}

/**
 * @brief Marks the CGI output pipe as closed.
 */
void CGIHandler::closeOutput()
{
    outputClosed_ = true;
    outputPipe_[pipe_io::READ_END] = fd::INVALID_FD;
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
    if (body.size() > cgi::MAX_OUTPUT_SIZE)
    {
        throw CGIError(
            CGIError::INTERNAL_ERROR,
            HTTP_BAD_GATEWAY,
            "CGI output exceeds maximum allowed size"
        );
    }
}
