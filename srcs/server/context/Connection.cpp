#include <sys/socket.h>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <string>

#include "server/context/ASocketContext.hpp"
#include "utils.hpp"
#include "server/Server.hpp"

// ============= Ctor & Dtor =============

Connection::Connection(int clientFd, core::ListenerRuntime * listener)
    : clientFd_(clientFd),
      status_(HTTP_OK),
      listener_(listener),
      server_(NULL),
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
    if (!headersComplete_ && inputBuffer_.size() > http::HEADER_BUFFER_SIZE)
    {
        setError(HTTP_HEADERS_TOO_LARGE);
        return ;
    }
    inputBuffer_.append(data, len);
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
            state_ == CGI_RUNNING
        )
    );
    
}

/**
 * @brief Marks the connection as failed and prepares an error response.
 *
 * @param status The HTTP status code to use for the error response.
 */
void Connection::setError(http_status status)
{
    keepAlive_ = false;
    shouldClose_ = true;
    status_ = status;
    state_ = WRITING;

    buildErrorResponse(status);
}


void Connection::writingProcess()
{
    if (hasPendingWriteData()) return;

    if (shouldClose_ || !keepAlive_)
    {
        shouldClose_ = true;
        state_ = CONNECTION_CLOSED;
        return;
    }

    reset();
}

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

        if (status_ > HTTP_SUCCESS_MAX) break ;

        const bool stateChanged = (state_ != startingState);
        const bool bufferConsumed = (inputBuffer_.size() != startingBufferSize);

        if (!stateChanged && !bufferConsumed) isWorking = false;
    }
}

/**
 * @brief Parses the HTTP header section from the input buffer.
 */
void Connection::parseHeader()
{
	const int HTTP_SUCCESS_MAX = 299;

    size_t pos = inputBuffer_.find(http::HEADER_END);
    if (pos == std::string::npos) return ;

    const std::size_t headerLen = pos + std::strlen(http::HEADER_END);

	try
	{
        std::string headerPart = inputBuffer_.substr(0, headerLen);
        inputBuffer_.erase(0, headerLen);

		if (!request_.parseHeaderBlock(headerPart, status_))
		{
			if (status_ < HTTP_SUCCESS_MAX) status_ = HTTP_BAD_REQUEST;
			setError(status_);        
			return ;
		}

		headersComplete_ = true;
		contentLength_ = request_.getContentLength();
		state_ = RESOLVING_SERVER;
	}
	catch(const std::exception& e)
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
			return ;
		}

		if (contentLength_ > getMaxBodyClient())
		{
			setError(HTTP_PAYLOAD_TOO_LARGE);
			return ;
		}

		if (inputBuffer_.size() < contentLength_) return ;

		std::string body = inputBuffer_.substr(0, contentLength_);
		inputBuffer_.erase(0, contentLength_);
		request_.setBody(body);
		state_ = PROCESSING;
	}
	catch(const std::exception& e)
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
        if (pos == std::string::npos) return ;

        std::string hexSize = inputBuffer_.substr(0, pos);
        long chunkSize = strtol(hexSize.c_str(), NULL, base);

        if (request_.getBodySize() + chunkSize > getMaxBodyClient())
        {
            setError(HTTP_PAYLOAD_TOO_LARGE);
            return ;
        }

        const size_t requiredSize = pos + chunkSize + CRLF_LEN + CRLF_LEN;
        if (inputBuffer_.size() < requiredSize) return ;

        if (chunkSize == 0)
        {
            inputBuffer_.erase(0, pos + CRLF_LEN + CRLF_LEN);
            state_ = PROCESSING;
            return ;
        }

        std::string chunkData = inputBuffer_.substr(pos + CRLF_LEN, chunkSize);
        request_.appendBody(chunkData);

        inputBuffer_.erase(0, pos + chunkSize + CRLF_LEN + CRLF_LEN);
    }
}

/**
 * @brief Resets the connection state to prepare for the next HTTP request.
 */
void Connection::reset()
{
    status_  = HTTP_OK;
    state_ = READING_HEADERS;
    headersComplete_ = false;
    keepAlive_ = true;
    shouldClose_ = false;
    contentLength_ = 0;
    inputBuffer_.clear();
    outputBuffer_.clear();
    request_.reset();
    response_.reset();
}

// ============= Getters & Setters =============

bool Connection::hasOutput() const
{
    return (!outputBuffer_.empty());
}

bool Connection::hasPendingWriteData() const
{
    return (!outputBuffer_.empty());
}

bool Connection::wantsClose() const
{
    return (shouldClose_);
}

const char *Connection::getWriteBufferData() const
{
    if (outputBuffer_.empty()) return (NULL);
    return (outputBuffer_.c_str());
}

size_t Connection::getWriteBufferSize() const
{
    return (outputBuffer_.size());
}

void Connection::consumeWrittenBytes(size_t bytes)
{
    if (bytes == 0 || outputBuffer_.empty()) return;

    if (bytes >= outputBuffer_.size())
    {
        outputBuffer_.clear();
        return;
    }

    outputBuffer_.erase(0, bytes);
}

std::string& Connection::getInputBuffer()
{
    return (inputBuffer_);
}

size_t Connection::getMaxBodyClient() const
{
    if (!server_) return (0);

    return (server_->getClientMaxBodySize().getValue());
}

ConnectionState Connection::getState() const
{
	return (state_);
}

bool Connection::isCgiRunning() const
{
    return (state_ == CGI_RUNNING);
}

int Connection::getCgiInputFd() const
{
    return (cgi_.getInputFd());
}

int Connection::getCgiOutputFd() const
{
    return (cgi_.getOutputFd());
}

bool Connection::handleCgiInput()
{
    return (cgi_.writeInput());
}

bool Connection::handleCgiOutput()
{
    return (cgi_.readOutput());
}

void Connection::closeCgiInput()
{
    cgi_.closeInput();
}

void Connection::closeCgiOutput()
{
    cgi_.closeOutput();
}

void Connection::failCgi(http_status status)
{
    setError(status);
}

void Connection::displayRequest(std::ostream& os) const
{
    request_.display(os);
}

const http::Request& Connection::getRequest() const
{
    return (request_);
}

const cfg::Location* Connection::getMatchedLocation() const
{
    return (location_);
}
