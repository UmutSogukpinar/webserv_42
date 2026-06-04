// ===== Built-in includes =====
#include <sys/socket.h>
#include <sys/epoll.h>
#include <unistd.h>
#include <cstring>
#include <cerrno>
#include <iostream>

// ===== Custom includes =====
#include "utils.hpp"
#include "cgi/CGIError.hpp"
#include "server/Server.hpp"
#include "server/exceptions/ServerError.hpp"
#include "server/context/ASocketContext.hpp"

// ============= Ctor & Dtor =============

ClientContext::ClientContext(
    int fd,
    core::ListenerRuntime * listener
)
    : ASocketContext(fd, listener),
    conn_(fd, listener),
    cgiRegistered_(false),
    requestStartedAt_(0),
    bodyStartedAt_(0),
    writeStartedAt_(0),
    cgiInputCtx_(NULL),
    cgiOutputCtx_(NULL)
{}

ClientContext::~ClientContext()
{
    cleanupCgiContexts();
}

// ============= Event Handling =============

/**
 * @brief Handles epoll events for the client connection.
 *
 * This function is the main event dispatcher for a client socket. It first
 * checks whether the connection should be closed because of epoll-level
 * events, then handles readable and writable events in order.
 *
 * If the request has been fully received, the connection is updated to listen
 * for both read and write events so the response can be sent while still
 * detecting further socket activity.
 *
 * @param events The epoll event flags received for this client socket.
 */
void ClientContext::handleEvent(uint32_t events)
{
    touch();

    if (shouldCloseFromEvents(events))
    {
        markForDeletion();
        return ;
    }

    if (handleReadEvent(events)) return ;

    if (conn_.isCgiRunning())
    {
        registerCgiContexts();
        return ;
    }

    if (conn_.doesRequestFinish())
        updateEvents(EPOLLIN | EPOLLOUT | EPOLLRDHUP);

    if (handleWriteEvent(events)) return ;
}

void ClientContext::handleTimeout(std::time_t now)
{
    static const std::time_t CLIENT_IDLE_TIMEOUT_SECONDS = 30;
    static const std::time_t HEADER_DEADLINE_SECONDS = 10;
    static const std::time_t BODY_DEADLINE_SECONDS = 30;
    static const std::time_t WRITE_DEADLINE_SECONDS = 30;

    if (conn_.isCgiRunning()) return ;

    const ConnectionState state = conn_.getState();

    if ((state == READING_HEADERS || state == RESOLVING_SERVER)
        && requestStartedAt_ != 0
        && now - requestStartedAt_ >= HEADER_DEADLINE_SECONDS)
    {
        markForDeletion();
        return ;
    }

    if (state == READING_BODY
        && bodyStartedAt_ != 0
        && now - bodyStartedAt_ >= BODY_DEADLINE_SECONDS)
    {
        markForDeletion();
        return ;
    }

    if (state == WRITING
        && writeStartedAt_ != 0
        && now - writeStartedAt_ >= WRITE_DEADLINE_SECONDS)
    {
        markForDeletion();
        return ;
    }

    if (requestStartedAt_ != 0) return ;

    if (now - getLastActivity() >= CLIENT_IDLE_TIMEOUT_SECONDS)
        markForDeletion();
}

/**
 * @brief Checks whether epoll reported a connection-closing event.
 *
 * @param events The epoll event flags to inspect.
 *
 * @return true if the connection should be closed, false otherwise.
 */
bool ClientContext::shouldCloseFromEvents(uint32_t events) const
{
    return (events & (EPOLLHUP | EPOLLERR | EPOLLRDHUP));
}

/**
 * @brief Handles readable events for the client connection.
 *
 * @param events The epoll event flags received for this client socket.
 *
 * @return false because this function does not currently stop event handling
 *         by itself.
 *
 * @throws core::ServerError If EOF is reached before the request is complete.
 */

bool ClientContext::handleReadEvent(uint32_t events)
{
    if (!(events & EPOLLIN)) return (false);

    bool readEofReached = handleRead();

    if (conn_.doesRequestFinish())
    {
        process();
        return (false);
    }

    if (readEofReached) throw core::ServerError("", "", 0);

    return (false);
}

bool ClientContext::handleRead()
{
    static const int MAX_READS_PER_EVENT = 8;
    int reads = 0;

	while (reads < MAX_READS_PER_EVENT)
	{
		char buffer[BUFFER_SIZE];
		const ssize_t bytes = recv(fd_, buffer, sizeof(buffer), 0);

		if (bytes > 0)
		{
            if (requestStartedAt_ == 0)
                requestStartedAt_ = std::time(NULL);
            ++reads;
			conn_.feed(buffer, bytes);
			conn_.readingProcess();
            updateBodyTimer();
			continue ;
		}

		if (bytes == 0) return (true);

        // ====== case: bytes < 0 ======

		if (errno == EINTR) continue;
		if (errno == EAGAIN || errno == EWOULDBLOCK) return (false);

		throw core::ServerError("recv", "", core::FATAL_HTTP_SERVER_ERROR, errno);
	}

    return (false);
}

bool ClientContext::handleWriteEvent(uint32_t events)
{
    if (!(events & EPOLLOUT)) return (false);

    bool peerClosed = handleWrite();
    if (peerClosed)
    {
        markForDeletion();
        return (true);
    }

    return (false);
}

bool ClientContext::handleWrite()
{
    static const int MAX_WRITES_PER_EVENT = 8;
    int writes = 0;

    while (writes < MAX_WRITES_PER_EVENT)
    {
        if (!conn_.hasPendingWriteData())
        {
            conn_.writingProcess();
            if (!conn_.wantsClose())
            {
                resetRequestTimers();
                updateEvents(EPOLLIN | EPOLLRDHUP);
            }
            return (conn_.wantsClose());
        }

        const ssize_t bytes = send(
            fd_,
            conn_.getWriteBufferData(),
            conn_.getWriteBufferSize(),
            0
        );

        if (bytes > 0)
        {
            ++writes;
            conn_.consumeWrittenBytes(static_cast<size_t>(bytes));
            if (!conn_.hasPendingWriteData())
            {
                conn_.writingProcess();
                if (!conn_.wantsClose())
                {
                    resetRequestTimers();
                    updateEvents(EPOLLIN | EPOLLRDHUP);
                }
                return (conn_.wantsClose());
            }
            continue ;
        }

        if (bytes == 0) return (true);

		// ======== bytes < 0 case ========

        if (errno == EINTR) continue;
        if (errno == EAGAIN || errno == EWOULDBLOCK) return (false);
        if (errno == EPIPE || errno == ECONNRESET) return (true);

        throw core::ServerError("send", "", core::FATAL_HTTP_SERVER_ERROR, errno);
    }

    return (false);
}

void ClientContext::process()
{
    if (isClosed_)
    {
        markForDeletion();
        return ;
    }

    conn_.processRequest();
    updateWriteTimer();
}

void ClientContext::resetRequestTimers()
{
    requestStartedAt_ = 0;
    bodyStartedAt_ = 0;
    writeStartedAt_ = 0;
}

void ClientContext::updateBodyTimer()
{
    if (conn_.getState() == READING_BODY && bodyStartedAt_ == 0)
        bodyStartedAt_ = std::time(NULL);
}

void ClientContext::updateWriteTimer()
{
    if (conn_.getState() == WRITING && writeStartedAt_ == 0)
        writeStartedAt_ = std::time(NULL);
}

void ClientContext::registerCgiContexts()
{
    if (cgiRegistered_) return ;

    const int epfd = ASocketContext::getEpollFd();

    int inputFd = conn_.getCgiInputFd();
    if (inputFd >= 0)
    {
        CgiContext* inputCtx = new CgiContext(inputFd, this, CGI_INPUT_CONTEXT);
        epoll_event ev = makeEpollEvent(EPOLLOUT | EPOLLRDHUP, inputCtx);
        if (epoll_ctl(epfd, EPOLL_CTL_ADD, inputFd, &ev) < 0)
        {
            delete inputCtx;
            throw core::ServerError(
                "epoll_ctl(CGI input)",
                "",
                core::FATAL_HTTP_SERVER_ERROR,
                errno
            );
        }
        cgiInputCtx_ = inputCtx;
    }

    int outputFd = conn_.getCgiOutputFd();
    if (outputFd >= 0)
    {
        CgiContext* outputCtx =
            new CgiContext(outputFd, this, CGI_OUTPUT_CONTEXT);
        epoll_event ev = makeEpollEvent(EPOLLIN | EPOLLRDHUP, outputCtx);
        if (epoll_ctl(epfd, EPOLL_CTL_ADD, outputFd, &ev) < 0)
        {
            delete outputCtx;
            throw core::ServerError(
                "epoll_ctl(CGI output)",
                "",
                core::FATAL_HTTP_SERVER_ERROR,
                errno
            );
        }
        cgiOutputCtx_ = outputCtx;
    }

    cgiRegistered_ = true;
}

void ClientContext::cleanupCgiContexts()
{
    cleanupCgiContext(cgiInputCtx_);
    cleanupCgiContext(cgiOutputCtx_);
    cgiRegistered_ = false;
}

void ClientContext::cleanupCgiContext(CgiContext*& ctx)
{
    if (!ctx) return ;

    const int epfd = ASocketContext::getEpollFd();
    const int cgiFd = ctx->getFd();

    if (cgiFd >= 0)
    {
        epoll_ctl(epfd, EPOLL_CTL_DEL, cgiFd, NULL);
        close(cgiFd);
    }

    ctx->detachClient();
    delete ctx;
    ctx = NULL;
}

bool ClientContext::handleCgiInputEvent(uint32_t events)
{
    try
    {
        if (events & (EPOLLERR | EPOLLHUP | EPOLLRDHUP))
        {
            conn_.closeCgiInput();
            return (true);
        }

        if (!(events & EPOLLOUT)) return (false);

        return (conn_.handleCgiInput());
    }
    catch (const CGIError& e)
    {
        conn_.failCgi(static_cast<http_status>(e.getStatusCode()));
    }
    catch (const std::exception&)
    {
        conn_.failCgi(HTTP_INTERNAL_SERVER_ERROR);
    }

    updateEvents(EPOLLIN | EPOLLOUT | EPOLLRDHUP);
    return (true);
}

bool ClientContext::handleCgiOutputEvent(uint32_t events)
{
    try
    {
        if (events & EPOLLERR)
        {
            conn_.closeCgiOutput();
            conn_.failCgi(HTTP_BAD_GATEWAY);
            cgiRegistered_ = false;
            updateEvents(EPOLLIN | EPOLLOUT | EPOLLRDHUP);
            return (true);
        }

        if (events & (EPOLLIN | EPOLLHUP | EPOLLRDHUP | EPOLLERR))
            conn_.handleCgiOutput();

        if (conn_.finalizeCgiIfReady())
        {
            conn_.closeCgiOutput();
            cgiRegistered_ = false;
            updateWriteTimer();
            updateEvents(EPOLLIN | EPOLLOUT | EPOLLRDHUP);
            return (true);
        }
    }
    catch (const CGIError& e)
    {
        conn_.failCgi(static_cast<http_status>(e.getStatusCode()));
        cgiRegistered_ = false;
        updateWriteTimer();
        updateEvents(EPOLLIN | EPOLLOUT | EPOLLRDHUP);
        return (true);
    }
    catch (const std::exception&)
    {
        conn_.failCgi(HTTP_INTERNAL_SERVER_ERROR);
        cgiRegistered_ = false;
        updateWriteTimer();
        updateEvents(EPOLLIN | EPOLLOUT | EPOLLRDHUP);
        return (true);
    }

    return (false);
}

bool ClientContext::handleCgiTimeout(CgiContextType)
{
    if (!conn_.isCgiRunning()) return (true);

    if (!conn_.checkCgiTimeout()) return (false);

    cgiRegistered_ = false;
    updateWriteTimer();
    updateEvents(EPOLLIN | EPOLLOUT | EPOLLRDHUP);
    return (true);
}

void ClientContext::unregisterCgiContext(CgiContext* ctx, CgiContextType type)
{
    if (type == CGI_INPUT_CONTEXT && cgiInputCtx_ == ctx)
        cgiInputCtx_ = NULL;
    else if (type == CGI_OUTPUT_CONTEXT && cgiOutputCtx_ == ctx)
        cgiOutputCtx_ = NULL;

    if (!cgiInputCtx_ && !cgiOutputCtx_)
        cgiRegistered_ = false;
}
