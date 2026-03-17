#include <cstddef>
#include <string>
#include <sys/socket.h>
#include <cstdlib>

#include "server/context/ASocketContext.hpp"
#include "utils.hpp"
#include <cstring>
#include "server/Server.hpp"

// ============= Ctor & Dtor =============

Connection::Connection(int clientFd, core::ListenerRuntime * listener, cfg::Server *server)
    : clientFd_(clientFd),
      status_(HTTP_BAD_REQUEST),
      listener_(listener),
      server_(server),
      state_(READING_HEADERS),
      contentLength_(0),
      headersComplete_(false),
      keepAlive_(true),
      shouldClose_(false)
{}

Connection::~Connection() {}

// ======================= Methods =======================

/**
 * @brief Feeds incoming data into the connection's input buffer.
 *
 * @param data Pointer to the incoming data received from the client socket.
 * @param len  Number of bytes contained in the incoming data buffer.
 */
void Connection::feed(const char *data, size_t len)
{
    if (!headersComplete_)
    {
        if (inputBuffer_.size() > http::HEADER_BUFFER_SIZE)
        {
            keepAlive_ = false;
            shouldClose_ = true;
            state_ = WRITING;
            status_ = HTTP_HEADERS_TOO_LARGE;
            return ;
        }
    }

    inputBuffer_.append(data, len);
}
// TODO: 
// void Connection::writingProcess()
// {
//     if (!hasPendingWriteData())
//     {
//         if (shouldCloseAfterWrite_) state_ = CONNECTION_CLOSED;
//         else reset();
//     }
// }

/**
 * @brief Processes incoming request data based on the current connection state.
 *
 * This function drives the request parsing state machine. While work can still
 * be performed, it repeatedly executes the appropriate parsing routine
 * depending on the current state:
 *
 * - READING_HEADERS → parses HTTP headers.
 * 
 * - READING_BODY    → parses the request body.
 */
void Connection::readingProcess()
{
    bool isWorking = true;

    while (isWorking)
    {
        int startingState = state_;

        switch (state_)
        {
            case READING_HEADERS:
                parseHeader();
                break;

            case READING_BODY:
                parseBody();
                break;

            default:
                isWorking = false;
                break;
        }

        if (state_ == startingState || inputBuffer_.empty())
            isWorking = false;
    }
}

/**
 * @brief Parses the HTTP header section from the input buffer.
 *
 * When a complete header block is available:
 * 
 * - The header portion is extracted from the buffer.
 * 
 * - The extracted header is passed to Request::parseHeaderBlock().
 * 
 * - If parsing fails, the connection transitions to WRITING in order
 *   to send an error response.
 *
 * If parsing succeeds:
 * 
 * - The headers are marked as complete.
 * 
 * - The Content-Length value is retrieved.
 * 
 * - The connection state transitions to:
 *     READING_BODY  → if a request body is expected.
 *     PROCESSING    → if no body is present.
 */
void Connection::parseHeader()
{
    size_t pos = inputBuffer_.find(http::HEADER_END);
    if (pos == std::string::npos) return ;

    const std::size_t headerLen = pos + std::strlen(http::HEADER_END);
    std::string headerPart = inputBuffer_.substr(0, headerLen);
    inputBuffer_.erase(0, pos + headerLen);

    if (!request_.parseHeaderBlock(headerPart, status_))
    {
        state_ = WRITING;
        return ;
    }

    headersComplete_ = true;
    contentLength_ = request_.getContentLength();

    if (contentLength_ > 0) state_ = READING_BODY;
    else state_ = PROCESSING;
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

    if (isChunked)
    {
        parseChunkedBody();
        return ;
    }

    if (contentLength_ > getMaxBodyClient())
    {
        status_ = HTTP_PAYLOAD_TOO_LARGE;
        state_ = WRITING;
        return ;
    }

    if (inputBuffer_.size() < contentLength_) return ;

    std::string body = inputBuffer_.substr(0, contentLength_);
    inputBuffer_.erase(0, contentLength_);
    request_.setBody(body);
    state_ = PROCESSING;
}

/**
 * @brief Parses a chunked HTTP request body.
 *
 * Each chunk consists of:
 *
 *     <hex chunk size>\r\n
 *     <chunk data>\r\n
 *
 * The function repeatedly:
 * 
 * - Reads the chunk size in hexadecimal.
 * 
 * - Waits until the complete chunk data is available in the buffer.
 * 
 * - Appends the chunk data to the request body.
 * 
 * - Removes the processed data from the input buffer.
 */
void Connection::parseChunkedBody()
{
    const std::string CRLF = "\r\n";
    const size_t CRLF_LEN = CRLF.length();

    while (true)
    {
        size_t pos = inputBuffer_.find(CRLF);
        if (pos == std::string::npos) return;

        std::string hexSize = inputBuffer_.substr(0, pos);
        long chunkSize = strtol(hexSize.c_str(), NULL, 16);

        if (request_.getBodySize() + chunkSize > getMaxBodyClient())
        {
            status_ = HTTP_PAYLOAD_TOO_LARGE;
            state_ = WRITING;
            return ;
        }

        const size_t requiredSize = pos + CRLF_LEN + chunkSize + CRLF_LEN;
        if (inputBuffer_.size() < requiredSize) return ;

        if (chunkSize == 0)
        {
            inputBuffer_.erase(0, pos + CRLF_LEN + CRLF_LEN);
            state_ = PROCESSING;
            return ;
        }

        std::string chunkData = inputBuffer_.substr(pos + CRLF_LEN, chunkSize);
        request_.appendBody(chunkData);

        inputBuffer_.erase(0, pos + CRLF_LEN + chunkSize + CRLF_LEN);
    }
}

/**
 * @brief Flushes the pending response data to the client socket.
 *
 * @return ssize_t
 *         Number of bytes sent on success,
 *         0 if there is nothing to send,
 *         or -1 if the send() system call fails.
 */
ssize_t Connection::flush()
{
    if (outputBuffer_.empty()) return (0);

    ssize_t sent = send(
        clientFd_,
        outputBuffer_.c_str(),
        outputBuffer_.size(),
        0
    );

    if (sent > 0) outputBuffer_.erase(0, sent);

    if (outputBuffer_.empty())
    {
        if (!keepAlive_)
        {
            shouldClose_ = true;
            state_ = CONNECTION_CLOSED;
        }
        else reset();
    }

    return (sent);
}

/**
 * @brief Resets the connection state to prepare for the next HTTP request.
 */
void Connection::reset()
{
    status_  = HTTP_BAD_REQUEST;
    state_ = READING_HEADERS;
    headersComplete_ = false;
    keepAlive_ = true;
    shouldClose_ = false;
    contentLength_ = 0;
    inputBuffer_.clear();
}

// ============= Getters & Setters =============

bool Connection::hasOutput() const
{
    return (!outputBuffer_.empty());
}

bool Connection::wantsClose() const
{
    return (shouldClose_);
}

std::string& Connection::getInputBuffer()
{
    return (inputBuffer_);
}

// TODO: Check that should I use exception on NULL listener_ case?
size_t Connection::getMaxBodyClient() const
{
    if (!listener_) return (0);

    return (listener_->getMaxBodySize());
}

ConnectionState Connection::getState() const
{
	return (state_);
}
