#include <cstdlib>
#include <cstring>
#include <string>

#include "server/context/ASocketContext.hpp"
#include "utils.hpp"

/**
 * @brief Drives the request reading state machine while progress is possible.
 *
 * Handled states:
 * - READING_HEADERS  → parses the HTTP header section.
 * - RESOLVING_SERVER → resolves the matching virtual server/location.
 * - READING_BODY     → parses the request body.
 *
 * Processing stops when:
 * - the connection reaches a state not handled by this function,
 * - an HTTP error status is set,
 * - no state change occurs and no input buffer data is consumed.
 */
void Connection::readingProcess()
{
    bool isWorking = true;
    const int HTTP_SUCCESS_MAX = 299;

    while (isWorking)
    {
        const int startingState = state_;
        const std::size_t startingBufferSize = inputBuffer_.size();

        switch (state_)
        {
        case READING_HEADERS:
            parseHeader();
            break;

        case RESOLVING_SERVER:
            resolveServer();
            break;

        case READING_BODY:
            parseBody();
            break;

        default:
            isWorking = false;
            break;
        }

        if (status_ > HTTP_SUCCESS_MAX)
            break;

        const bool stateChanged = (state_ != startingState);
        const bool bufferConsumed = (inputBuffer_.size() != startingBufferSize);

        if (!stateChanged && !bufferConsumed)
            isWorking = false;
    }
}

/**
 * @brief Parses the HTTP header section from the input buffer.
 */
void Connection::parseHeader()
{
    const int HTTP_SUCCESS_MAX = 299;

    size_t pos = inputBuffer_.find(http::HEADER_END);
    if (pos == std::string::npos)
        return;

    const std::size_t headerLen = pos + std::strlen(http::HEADER_END);

    try
    {
        std::string headerPart = inputBuffer_.substr(0, headerLen);
        inputBuffer_.erase(0, headerLen);

        if (!request_.parseHeaderBlock(headerPart, status_))
        {
            if (status_ < HTTP_SUCCESS_MAX)
                status_ = HTTP_BAD_REQUEST;
            setError(status_);
            return;
        }

        headersComplete_ = true;
        contentLength_ = request_.getContentLength();
        state_ = RESOLVING_SERVER;
    }
    catch (const std::exception &e)
    {
        setError(HTTP_INTERNAL_SERVER_ERROR);
    }
}

/**
 * @brief Parses the HTTP request body from the input buffer.
 *
 * - If the request uses chunked transfer encoding, parsing is delegated
 *   to parseChunkedBody().
 *
 * - Otherwise the function waits until the buffer contains at least
 *   `contentLength_` bytes before extracting the body.
 */
void Connection::parseBody()
{
    bool isChunked = request_.getIsChunked();

    try
    {
        if (isChunked)
        {
            parseChunkedBody();
            return;
        }

        if (contentLength_ > getMaxBodyClient())
        {
            setError(HTTP_PAYLOAD_TOO_LARGE);
            return;
        }

        if (inputBuffer_.size() < contentLength_)
            return;

        std::string body = inputBuffer_.substr(0, contentLength_);
        inputBuffer_.erase(0, contentLength_);
        request_.setBody(body);
        state_ = PROCESSING;
    }
    catch (const std::exception &e)
    {
        setError(HTTP_INTERNAL_SERVER_ERROR);
    }
}

/**
 * @brief Parses a chunked HTTP request body.
 *
 * Each chunk consists of:
 *
 *     <hex chunk size>\r\n
 *     <chunk data>\r\n
 */
void Connection::parseChunkedBody()
{
    const std::string CRLF = "\r\n";
    const size_t CRLF_LEN = CRLF.length();
    const int base = 16;

    while (true)
    {
        size_t pos = inputBuffer_.find(CRLF);
        if (pos == std::string::npos)
            return;

        std::string hexSize = inputBuffer_.substr(0, pos);
        long chunkSize = strtol(hexSize.c_str(), NULL, base);

        if (request_.getBodySize() + chunkSize > getMaxBodyClient())
        {
            setError(HTTP_PAYLOAD_TOO_LARGE);
            return;
        }

        const size_t requiredSize = pos + chunkSize + CRLF_LEN + CRLF_LEN;
        if (inputBuffer_.size() < requiredSize)
            return;

        if (chunkSize == 0)
        {
            inputBuffer_.erase(0, pos + CRLF_LEN + CRLF_LEN);
            state_ = PROCESSING;
            return;
        }

        std::string chunkData = inputBuffer_.substr(pos + CRLF_LEN, chunkSize);
        request_.appendBody(chunkData);

        inputBuffer_.erase(0, pos + chunkSize + CRLF_LEN + CRLF_LEN);
    }
}
