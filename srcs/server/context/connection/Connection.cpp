#include <sys/socket.h>
#include <sys/sendfile.h>
#include <unistd.h>
#include <cstddef>
#include <cstring>
#include <string>

#include "server/context/connection/Connection.hpp"
#include "utils.hpp"
#include "server/Server.hpp"

// ============= Ctor & Dtor =============

Connection::Connection(int clientFd, core::ListenerRuntime *listener)
    : clientFd_(clientFd),
      status_(HTTP_OK),
      listener_(listener),
      server_(NULL),
      location_(NULL),
      state_(READING_HEADERS),
      responseFileFd_(-1),
      responseFileOffset_(0),
      responseFileSize_(0),
      contentLength_(0),
      headersComplete_(false),
      keepAlive_(true),
      shouldClose_(false)
{
}

Connection::~Connection()
{
    closeResponseFile();
}

// ======================= Methods =======================

/**
 * @brief Feeds incoming data into the connection's input buffer.
 *
 * @param data Pointer to the incoming data received from the client socket.
 * @param len  Number of bytes contained in the incoming data buffer.
 */
void Connection::feed(const char *data, size_t len)
{
    inputBuffer_.append(data, len);

    if (!headersComplete_)
    {
        const size_t headerEnd = inputBuffer_.find(http::HEADER_END);
        const size_t headerSize = headerEnd == std::string::npos
            ? inputBuffer_.size()
            : headerEnd + std::strlen(http::HEADER_END);

        if (headerSize > http::HEADER_BUFFER_SIZE)
            setError(HTTP_HEADERS_TOO_LARGE);
    }
}

/**
 * @brief Checks whether request reading and resolution are finished.
 *
 * @return true if the request is no longer in an input/resolution state,
 * false otherwise.
 */
bool Connection::doesRequestFinish() const
{
    return (
        !(
            state_ == READING_HEADERS ||
            state_ == READING_BODY ||
            state_ == RESOLVING_SERVER ||
            state_ == CGI_RUNNING));
}

/**
 * @brief Marks the connection as failed and prepares an error response.
 *
 * @param status The HTTP status code to use for the error response.
 */
void Connection::setError(http_status status)
{
    closeResponseFile();
    keepAlive_ = false;
    shouldClose_ = true;
    status_ = status;
    state_ = WRITING;

    buildErrorResponse(status);
}

/**
 * @brief Advances the write-side state after pending output is consumed.
 */
void Connection::writingProcess()
{
    if (hasPendingWriteData())
        return;

    if (shouldClose_ || !keepAlive_)
    {
        shouldClose_ = true;
        state_ = CONNECTION_CLOSED;
        return;
    }

    reset();
}

/**
 * @brief Resets the connection state to prepare for the next HTTP request.
 */
void Connection::reset()
{
    closeResponseFile();
    status_ = HTTP_OK;
    server_ = NULL;
    location_ = NULL;
    state_ = READING_HEADERS;
    headersComplete_ = false;
    keepAlive_ = true;
    shouldClose_ = false;
    contentLength_ = 0;
    outputBuffer_.clear();
    request_.reset();
    response_.reset();
}

// ============= Getters & Setters =============

/**
 * @brief Checks whether the connection has response bytes ready.
 *
 * @return true if the output buffer is not empty.
 */
bool Connection::hasOutput() const
{
    return (!outputBuffer_.empty());
}

/**
 * @brief Checks whether bytes for a subsequent pipelined request are buffered.
 */
bool Connection::hasBufferedInput() const
{
    return (!inputBuffer_.empty());
}

/**
 * @brief Checks whether there is still data waiting to be written.
 *
 * @return true if the output buffer contains unwritten bytes.
 */
bool Connection::hasPendingWriteData() const
{
    return (!outputBuffer_.empty() || hasPendingFileData());
}

/**
 * @brief Checks whether a static response file still has bytes to send.
 */
bool Connection::hasPendingFileData() const
{
    return (
        responseFileFd_ >= 0 &&
        responseFileOffset_ < responseFileSize_
    );
}

/**
 * @brief Sends part of the active static file directly to the client socket.
 */
ssize_t Connection::sendFileData(size_t maxBytes)
{
    if (!hasPendingFileData()) return (0);

    const off_t remaining = responseFileSize_ - responseFileOffset_;
    const size_t count = remaining < static_cast<off_t>(maxBytes)
        ? static_cast<size_t>(remaining)
        : maxBytes;

    const ssize_t sent = sendfile(
        clientFd_,
        responseFileFd_,
        &responseFileOffset_,
        count
    );

    if (sent == 0 || responseFileOffset_ >= responseFileSize_)
        closeResponseFile();

    return (sent);
}

/**
 * @brief Checks whether the connection should be closed.
 *
 * @return true if the connection must close after writing.
 */
bool Connection::wantsClose() const
{
    return (shouldClose_);
}

/**
 * @brief Returns a pointer to pending write data.
 *
 * @return Pointer to output buffer data, or NULL if empty.
 */
const char *Connection::getWriteBufferData() const
{
    if (outputBuffer_.empty()) return (NULL);

    return (outputBuffer_.c_str());
}

/**
 * @brief Returns the number of bytes pending in the write buffer.
 *
 * @return Output buffer size in bytes.
 */
size_t Connection::getWriteBufferSize() const
{
    return (outputBuffer_.size());
}

/**
 * @brief Consumes bytes that were successfully written to the socket.
 *
 * @param bytes Number of bytes written.
 */
void Connection::consumeWrittenBytes(size_t bytes)
{
    if (bytes == 0 || outputBuffer_.empty()) return ;

    if (bytes >= outputBuffer_.size())
    {
        outputBuffer_.clear();
        return;
    }

    outputBuffer_.erase(0, bytes);
}

/**
 * @brief Closes and clears the active static response file.
 */
void Connection::closeResponseFile()
{
    if (responseFileFd_ >= 0)
        close(responseFileFd_);

    responseFileFd_ = -1;
    responseFileOffset_ = 0;
    responseFileSize_ = 0;
}

/**
 * @brief Returns the mutable input buffer.
 *
 * @return Reference to buffered incoming bytes.
 */
std::string &Connection::getInputBuffer()
{
    return (inputBuffer_);
}

/**
 * @brief Returns the client body limit for the matched server.
 *
 * @return Maximum body size in bytes, or 0 if no server is resolved.
 */
size_t Connection::getMaxBodyClient() const
{
    if (!server_) return (0);

    return (server_->getClientMaxBodySize().getValue());
}

/**
 * @brief Returns the current connection state.
 *
 * @return Current state machine value.
 */
ConnectionState Connection::getState() const
{
    return (state_);
}

/**
 * @brief Checks whether the connection is waiting on CGI.
 *
 * @return true if the state is CGI_RUNNING.
 */
bool Connection::isCgiRunning() const
{
    return (state_ == CGI_RUNNING);
}

/**
 * @brief Returns the CGI input pipe file descriptor.
 *
 * @return CGI stdin write-side descriptor managed by the handler.
 */
int Connection::getCgiInputFd() const
{
    return (cgi_.getInputFd());
}

/**
 * @brief Returns the CGI output pipe file descriptor.
 *
 * @return CGI stdout read-side descriptor managed by the handler.
 */
int Connection::getCgiOutputFd() const
{
    return (cgi_.getOutputFd());
}

/**
 * @brief Writes pending request body data to the CGI process.
 *
 * @return true if CGI input is complete.
 */
bool Connection::handleCgiInput()
{
    return (cgi_.writeInput());
}

/**
 * @brief Reads available CGI output.
 *
 * @return true if CGI output has reached EOF.
 */
bool Connection::handleCgiOutput()
{
    return (cgi_.readOutput());
}

/**
 * @brief Checks whether CGI pipe I/O can continue immediately.
 *
 * @return true when CGI processing stopped only because its work quota ended.
 */
bool Connection::hasImmediateCgiWork() const
{
    return (cgi_.hasImmediateIoWork());
}

/**
 * @brief Closes the CGI input pipe.
 */
void Connection::closeCgiInput()
{
    cgi_.closeInput();
}

/**
 * @brief Closes the CGI output pipe.
 */
void Connection::closeCgiOutput()
{
    cgi_.closeOutput();
}

/**
 * @brief Fails the current CGI request with an HTTP status.
 *
 * @param status HTTP status to use for the error response.
 */
void Connection::failCgi(http_status status)
{
    setError(status);
}

/**
 * @brief Writes the parsed request to a stream for diagnostics.
 *
 * @param os Destination stream.
 */
void Connection::displayRequest(std::ostream &os) const
{
    request_.display(os);
}

/**
 * @brief Returns the parsed request object.
 *
 * @return Const reference to the current request.
 */
const http::Request &Connection::getRequest() const
{
    return (request_);
}

/**
 * @brief Returns the matched location configuration.
 *
 * @return Pointer to the resolved location, or NULL if unresolved.
 */
const cfg::Location *Connection::getMatchedLocation() const
{
    return (location_);
}
