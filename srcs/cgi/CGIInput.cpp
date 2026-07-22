#include <unistd.h>
#include <cerrno>

#include "cgi/CGIError.hpp"
#include "cgi/CGIHandler.hpp"
#include "constants/CgiConstants.hpp"
#include "http/Request.hpp"
#include "utils/utils.hpp"

/**
 * @brief Writes one bounded chunk of the request body to CGI stdin.
 *
 * @return true when the CGI input pipe is closed.
 */
bool CGIHandler::writeInput()
{
    immediateIoWork_ = false;
    if (inputClosed_) return (true);

    checkTimeout();

    const std::string& body = request_->getBody();
    const InputWriteResult result = writeBodyChunk(body);

    if (result == INPUT_WRITE_BLOCKED) return (false);
    if (result == INPUT_WRITE_BROKEN || bodyWritten_ >= body.size())
        closeInput();

    return (inputClosed_);
}

/**
 * @brief Attempts one bounded nonblocking write to CGI stdin.
 *
 * @return The result needed by writeInput() to continue, wait, or close.
 */
CGIHandler::InputWriteResult CGIHandler::writeBodyChunk(
    const std::string& body
)
{
    const std::size_t remaining = body.size() - bodyWritten_;
    const std::size_t writeSize = remaining < cgi::MAX_WRITE_SIZE
        ? remaining : cgi::MAX_WRITE_SIZE;
    const ssize_t written = write(
        inputPipe_[pipe_io::WRITE_END],
        body.c_str() + bodyWritten_,
        writeSize
    );

    if (written > 0)
    {
        bodyWritten_ += static_cast<std::size_t>(written);
        immediateIoWork_ = (bodyWritten_ < body.size());
        return (INPUT_WRITE_PROGRESS);
    }

    if (written == status::FAILURE)
    {
        if (errno == EAGAIN || errno == EINTR)
            return (INPUT_WRITE_BLOCKED);
        if (errno == EPIPE) return (INPUT_WRITE_BROKEN);

        throw CGIError(
            CGIError::INTERNAL_ERROR,
            HTTP_INTERNAL_SERVER_ERROR,
            "Failed to write request body to CGI pipe"
        );
    }

    return (INPUT_WRITE_BLOCKED);
}

bool CGIHandler::isInputClosed() const
{
    return (inputClosed_);
}

int CGIHandler::getInputFd() const
{
    return (inputPipe_[pipe_io::WRITE_END]);
}

void CGIHandler::closeInput()
{
    inputClosed_ = true;
    inputPipe_[pipe_io::WRITE_END] = fd::INVALID_FD;
}
