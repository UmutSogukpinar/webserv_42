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
 * @brief Reports whether CGI I/O can continue without another epoll event.
 */
bool CGIHandler::hasImmediateIoWork() const
{
    return (immediateIoWork_);
}
