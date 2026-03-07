#include <cstddef>
#include <string>
#include <sys/socket.h>

#include "server/context/ASocketContext.hpp"
#include "utils.hpp"

// ============= Ctor & Dtor =============

Connection::Connection(int clientFd, core::ListenerRuntime * listener, cfg::Server *server)
    : clientFd_(clientFd),
      listener_(listener),
      server_(server),
      state_(READING_HEADERS),
      contentLength_(0),
      headersComplete_(false),
      keepAlive_(true),
      shouldClose_(false),
      request_(new http::Request())
{
}

Connection::~Connection() 
{
    delete request_;
}

void Connection::feed(const char *data, size_t len)
{
    // headers too large
    if (!headersComplete_ && inputBuffer_.size() > HEADER_BUFFER_SIZE)
    {
        keepAlive_ = false;
        state_ = WRITING;
        // TODO: Implement response
        // response_.setStatusCode(HTTP_HEADERS_TOO_LARGE);
        // generateResponse();
        return ;
    }

    inputBuffer_.append(data, len);
}

void Connection::readingProcess()
{
    if (state_ == WRITING) return ;

    if (state_ == READING_HEADERS) parseHeaders();

    if (state_ == READING_BODY) parseBody();
}

void Connection::parseHeaders()
{
    int errorStatus = HTTP_BAD_REQUEST;
    size_t pos = inputBuffer_.find(HEADER_END);
    if (pos == std::string::npos) return ;

    const std::size_t headerLen = pos + sizeof(HEADER_END) - 1;
    std::string headerPart = inputBuffer_.substr(0, headerLen);
    inputBuffer_.erase(0, pos + headerLen);

    if (!request_->parseHeaderBlock(headerPart, errorStatus))
    {
        state_ = WRITING;
        return ;
    }

    headersComplete_ = true;
    int contentLength = request_->getContentLength();

    if (contentLength_ > 0) state_ = READING_BODY;
    else generateResponse();
}

void Connection::parseBody()
{
    if (inputBuffer_.size() < contentLength_) return ;

    std::string body = inputBuffer_.substr(0, contentLength_);
    inputBuffer_.erase(0, contentLength_);

    generateResponse();
}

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
            state_ = CLOSED;
        }
        else
            reset();
    }

    return (sent);
}

void Connection::reset()
{
    state_ = READING_HEADERS;
    headersComplete_ = false;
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

