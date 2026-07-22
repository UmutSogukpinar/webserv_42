#include <unistd.h>
#include <cerrno>

#include "cgi/CGIError.hpp"
#include "cgi/CGIHandler.hpp"
#include "constants/CgiConstants.hpp"
#include "utils/utils.hpp"

/**
 * @brief Reads a bounded number of chunks from CGI stdout.
 *
 * @return true when CGI output has reached EOF.
 */
bool CGIHandler::readOutput()
{
    immediateIoWork_ = false;
    if (outputClosed_) return (true);

    checkTimeout();

    int readCount = 0;
    while (readCount < cgi::MAX_READS_PER_EVENT)
    {
        char buffer[BUFFER_SIZE];
        const ssize_t bytesRead = read(
            outputPipe_[pipe_io::READ_END],
            buffer,
            sizeof(buffer)
        );

        if (bytesRead > 0)
        {
            ++readCount;
            output_.append(buffer, bytesRead);
            validateBodySize(output_);
            continue ;
        }

        if (bytesRead == 0)
        {
            outputClosed_ = true;
            break ;
        }

        if (errno == EAGAIN || errno == EINTR) break ;

        throw CGIError(
            CGIError::INTERNAL_ERROR,
            HTTP_INTERNAL_SERVER_ERROR,
            "Failed to read CGI output from pipe"
        );
    }

    if (readCount == cgi::MAX_READS_PER_EVENT && !outputClosed_)
        immediateIoWork_ = true;

    return (outputClosed_);
}

bool CGIHandler::isOutputClosed() const
{
    return (outputClosed_);
}

int CGIHandler::getOutputFd() const
{
    return (outputPipe_[pipe_io::READ_END]);
}

void CGIHandler::closeOutput()
{
    outputClosed_ = true;
    outputPipe_[pipe_io::READ_END] = fd::INVALID_FD;
}

void CGIHandler::validateBodySize(const std::string& body)
{
    if (body.size() <= cgi::MAX_OUTPUT_SIZE) return ;

    throw CGIError(
        CGIError::INTERNAL_ERROR,
        HTTP_BAD_GATEWAY,
        "CGI output exceeds maximum allowed size"
    );
}
