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
      shouldClose_(false)
{}

Connection::~Connection() {}

// ======================= Methods =======================

void Connection::feed(const char *data, size_t len)
{
    if (!headersComplete_)
    {
        // (413 Payload Too Large)
        if (inputBuffer_.size() > HEADER_BUFFER_SIZE)
        {
            keepAlive_ = false;
            shouldClose_ = true;
            state_ = WRITING;
            return ;
        }
    }

    inputBuffer_.append(data, len);
}

void Connection::readingProcess()
{
    bool isWorking = true;

    while (isWorking)
    {
        int startingState = state_;

        switch (state_)
        {
            case WRITING:
                isWorking = false;
                break;

            case READING_HEADERS:
                parseHeader();
                break;

            case READING_BODY:
                parseBody();
                break;

            case PROCESSING:
                isWorking = false;
                break;

            default:
                isWorking = false;
                break;
        }

        if (state_ == startingState || inputBuffer_.empty())
            isWorking = false;
    }
}

void Connection::parseHeader()
{
    int status = HTTP_BAD_REQUEST;
    size_t pos = inputBuffer_.find(HEADER_END);
    if (pos == std::string::npos) return ;

    const std::size_t headerLen = pos + sizeof(HEADER_END) - 1;
    std::string headerPart = inputBuffer_.substr(0, headerLen);
    inputBuffer_.erase(0, pos + headerLen);

    if (!request_.parseHeaderBlock(headerPart, status))
    {
        state_ = WRITING;
        return ;
    }

    headersComplete_ = true;
    int contentLength = request_.getContentLength();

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

