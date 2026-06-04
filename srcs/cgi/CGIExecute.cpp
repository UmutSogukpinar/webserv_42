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
#include "../../includes/http/Request.hpp"
#include "../../includes/config/directives/Location.hpp"

static const int CGI_TIMEOUT_SECONDS = 10;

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

bool CGIHandler::writeInput()
{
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
        bodyWritten_ += static_cast<std::size_t>(written);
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

bool CGIHandler::readOutput()
{
    if (outputClosed_) return (true);

    checkTimeout();

    static const int MAX_READS_PER_EVENT = 16;
    int reads = 0;

    while (reads < MAX_READS_PER_EVENT)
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

    return (outputClosed_);
}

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

bool CGIHandler::isComplete()
{
    checkTimeout();
    checkProcessExit();
    if (!outputClosed_ || !childExited_) return (false);

    validateExitStatus();
    return (true);
}

void CGIHandler::enforceTimeout()
{
    checkTimeout();
}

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

void CGIHandler::checkTimeout()
{
    if (childExited_ || startedAt_ == 0) return ;

    if (std::time(NULL) - startedAt_ <= CGI_TIMEOUT_SECONDS) return ;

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

bool CGIHandler::isInputClosed() const
{
    return (inputClosed_);
}

bool CGIHandler::isOutputClosed() const
{
    return (outputClosed_);
}

int CGIHandler::getInputFd() const
{
    return (inputPipe_[pipe_io::WRITE_END]);
}

int CGIHandler::getOutputFd() const
{
    return (outputPipe_[pipe_io::READ_END]);
}

void CGIHandler::closeInput()
{
    inputClosed_ = true;
    inputPipe_[pipe_io::WRITE_END] = fd::INVALID_FD;
}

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
