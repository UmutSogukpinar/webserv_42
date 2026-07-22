// ===== Built-in includes =====
#include <sys/epoll.h>

// ===== Custom includes =====
#include "server/exceptions/ServerError.hpp"
#include "server/context/client/ClientContext.hpp"
#include "constants/ServerConstants.hpp"

/**
 * @brief Checks whether an active operation exceeded its timeout.
 *
 * @param startedAt Timestamp at which the operation started.
 * @param now Current timestamp.
 * @param timeoutSeconds Maximum allowed duration in seconds.
 *
 * @return true when the active operation has a start time and timed out.
 */
static bool hasTimedOut(
    std::time_t startedAt,
    std::time_t now,
    std::time_t timeoutSeconds)
{
    return (startedAt != 0
        && now - startedAt >= timeoutSeconds);
}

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
    : ASocketContext(fd, listener, EPOLL_MODE_ONE_SHOT),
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

    if (events & EPOLLIN)
    {
        const bool readEofReached = handleReadEvent(events);

        if (conn_.getState() == PROCESSING)
            process();
        else if (readEofReached)
            throw core::ServerError("", "", 0);
    }

    if (conn_.isCgiRunning())
    {
        registerCgiContexts();
        return ;
    }

    if (conn_.doesRequestFinish())
        prepareResponseWrite();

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
    if (conn_.isCgiRunning()) return ;

    const ConnectionState state = conn_.getState();
    std::time_t startedAt = 0;
    std::time_t timeout = 0;

    if (state == READING_HEADERS || state == RESOLVING_SERVER)
    {
        startedAt = requestStartedAt_;
        timeout = server_limits::HEADER_TIMEOUT_SECONDS;
    }
    else if (state == READING_BODY)
    {
        startedAt = bodyStartedAt_;
        timeout = server_limits::BODY_TIMEOUT_SECONDS;
    }
    else if (state == WRITING)
    {
        startedAt = writeStartedAt_;
        timeout = server_limits::WRITE_TIMEOUT_SECONDS;
    }

    if (hasTimedOut(startedAt, now, timeout))
    {
        markForDeletion();
        return ;
    }

    if (requestStartedAt_ != 0) return ;

    if (now - getLastActivity() >= server_limits::CLIENT_IDLE_TIMEOUT_SECONDS)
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
 * @brief Arms the client socket to send a completed HTTP response.
 */
void ClientContext::prepareResponseWrite()
{
    cgiRegistered_ = false;
    updateWriteTimer();
    updateEvents(EPOLLOUT | EPOLLRDHUP);
}

/**
 * @brief Restores read-only interest for the next keep-alive request.
 */
void ClientContext::prepareNextRequest()
{
    resetRequestTimers();

    if (conn_.hasBufferedInput())
    {
        requestStartedAt_ = std::time(NULL);
        conn_.readingProcess();
        updateBodyTimer();

        if (conn_.getState() == PROCESSING)
            process();

        if (conn_.isCgiRunning())
        {
            registerCgiContexts();
            return ;
        }

        if (conn_.doesRequestFinish())
        {
            prepareResponseWrite();
            return ;
        }
    }

    updateEvents(EPOLLIN | EPOLLRDHUP);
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
