#include <cstddef>
#include <string>
#include <sys/socket.h>

#include "server/context/ASocketContext.hpp"
#include "utils.hpp"

// ============= Ctor & Dtor =============

Connection::Connection(int clientFd, http::ListenerRuntime *listener, cfg::Server *server)
    : clientFd_(clientFd),
      listener_(listener),
      server_(server),
      state_(READING_HEADERS),
      contentLength_(0),
      headersComplete_(false),
      keepAlive_(true),
      shouldClose_(false)
{
}

Connection::~Connection() {}

void Connection::feed(const char *data, size_t len)
{
    // headers too large
    if (!headersComplete_ && inputBuffer_.size() > HEADER_BUFFER_SIZE)
    {
        keepAlive_ = false;
        state_ = WRITING;
        response_.setStatusCode(HTTP_HEADERS_TOO_LARGE);
        generateResponse();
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
    size_t pos = inputBuffer_.find(HEADER_END);
    if (pos == std::string::npos) return ;

    headersComplete_ = true;

    const std::size_t headerLen = pos + sizeof(HEADER_END) - 1;
    std::string headerPart = inputBuffer_.substr(0, headerLen);

    inputBuffer_.erase(0, pos + headerLen);

    // detect content-length
    size_t clPos = headerPart.find("Content-Length:");
    if (clPos != std::string::npos)
    {
        std::stringstream ss(
            headerPart.substr(clPos + 15));
        ss >> contentLength_;
    }

    // detect keep-alive
    if (headerPart.find("Connection: close") != std::string::npos)
        keepAlive_ = false;


    if (contentLength_ > 0)
        state_ = READING_BODY;
    else
        generateResponse();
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

    ssize_t sent = send(clientFd_,
                        outputBuffer_.c_str(),
                        outputBuffer_.size(),
                        0);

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

