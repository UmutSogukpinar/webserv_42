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

/**
 * @brief Constructs a client socket context and its connection state machine.
 *
 * @param fd Client socket file descriptor.
 * @param listener Listener runtime that accepted the client.
 */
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

/**
 * @brief Cleans up CGI contexts owned by the client before destruction.
 */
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

/**
 * @brief Closes idle or stalled client connections.
 *
 * Applies separate deadlines for header parsing, body reading, response
 * writing, and fully idle keep-alive connections.
 *
 * @param now Current wall-clock timestamp in seconds.
 */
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

/**
 * @brief Drains readable bytes from the client socket into the connection.
 *
 * Reads up to a bounded number of chunks so one busy client cannot monopolize
 * the event loop.
 *
 * @return true if the peer closed the socket, false otherwise.
 *
 * @throws core::ServerError If recv fails with a fatal socket error.
 */
bool ClientContext::handleRead()
{
    static const int MAX_READS_PER_EVENT = 16;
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

/**
 * @brief Handles writable epoll events for the client connection.
 *
 * @param events The epoll event flags received for this client socket.
 *
 * @return true if the context was marked for deletion, false otherwise.
 */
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

/**
 * @brief Flushes pending response bytes to the client socket.
 *
 * Writes up to a bounded number of chunks, finalizes the response state when
 * the output buffer is drained, and restores read interest for keep-alive
 * connections.
 *
 * @return true if the peer closed or the response requires closing the socket.
 *
 * @throws core::ServerError If send fails with a fatal socket error.
 */
bool ClientContext::handleWrite()
{
    static const int MAX_WRITES_PER_EVENT = 16;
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

/**
 * @brief Processes the completed HTTP request into a response.
 */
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

/**
 * @brief Clears per-request timeout tracking values.
 */
void ClientContext::resetRequestTimers()
{
    requestStartedAt_ = 0;
    bodyStartedAt_ = 0;
    writeStartedAt_ = 0;
}

/**
 * @brief Starts the body read deadline when the connection enters body state.
 */
void ClientContext::updateBodyTimer()
{
    if (conn_.getState() == READING_BODY && bodyStartedAt_ == 0)
        bodyStartedAt_ = std::time(NULL);
}

/**
 * @brief Starts the response write deadline when writing begins.
 */
void ClientContext::updateWriteTimer()
{
    if (conn_.getState() == WRITING && writeStartedAt_ == 0)
        writeStartedAt_ = std::time(NULL);
}
