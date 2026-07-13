// ======= Built-in includes =======
#include <sys/epoll.h>
#include <cstring>
#include <cerrno>

// ======= Custom includes =======
#include "server/context/ASocketContext.hpp"
#include "server/Server.hpp"
#include "server/exceptions/ServerError.hpp"
#include "utils.hpp"


// ===================== ASocketContext =====================

// init static variable
int ASocketContext::epfd_ = -1;
std::set<ASocketContext*> ASocketContext::contexts_;

// Ctor
ASocketContext::ASocketContext(
    int fd,
    core::ListenerRuntime* listener,
    EpollMode epollMode
)
    : listener_(listener),
      fd_(fd),
      isClosed_(false),
      lastActivity_(std::time(NULL)),
      eventMask_(0),
      isInEpoll_(false),
      epollMode_(epollMode),
      isQueued_(false),
      queueRetryRequested_(false)
{
    contexts_.insert(this);
}

// Destructor
ASocketContext::~ASocketContext()
{
    contexts_.erase(this);
}


/**
 * @brief Updates the epoll interest mask for this socket context.
 *
 * @param newEvents New epoll event mask to monitor
 *        (e.g. EPOLLIN | EPOLLRDHUP or EPOLLIN | EPOLLOUT | EPOLLRDHUP).
 *        One-shot contexts add EPOLLONESHOT internally.
 *
 * @throws core::ServerError If epoll_ctl() fails while updating the socket.
 */
void ASocketContext::updateEvents(uint32_t newEvents)
{
    eventMask_ = newEvents;
    if (fd_ < 0 || isQueued_) return ;

    uint32_t monitoredEvents = newEvents;
    if (epollMode_ == EPOLL_MODE_ONE_SHOT)
        monitoredEvents |= EPOLLONESHOT;

    struct epoll_event ev = makeEpollEvent(monitoredEvents, this);

    if (!isInEpoll_)
    {
        if (epoll_ctl(getEpollFd(), EPOLL_CTL_ADD, fd_, &ev) == -1)
        {
            throw core::ServerError(
                "epoll_ctl",
                "",
                core::FATAL_HTTP_SERVER_ERROR,
                errno
            );
        }
        isInEpoll_ = true;
        return ;
    }

    if (epoll_ctl(getEpollFd(), EPOLL_CTL_MOD, fd_, &ev) == -1)
    {
        throw core::ServerError("epoll_ctl", 
            "", 
            core::FATAL_HTTP_SERVER_ERROR, 
            errno
        );
    }
}

/**
 * @brief Rearms this one-shot context using EPOLL_CTL_MOD and its last mask.
 */
void ASocketContext::rearmEpoll()
{
    if (fd_ < 0 || isClosed_ || eventMask_ == 0)
    {
        isQueued_ = false;
        return ;
    }

    isQueued_ = false;
    updateEvents(eventMask_);
}

/**
 * @brief Default timeout hook for socket contexts.
 */
void ASocketContext::handleTimeout(std::time_t) {}

/**
 * @brief Updates the last activity timestamp.
 */
void ASocketContext::touch()
{
    lastActivity_ = std::time(NULL);
}

/**
 * @brief Marks whether this context is already queued for event handling.
 *
 * @param queued New queued state.
 */
void ASocketContext::setQueued(bool queued)
{
    isQueued_ = queued;
}

/**
 * @brief Requests another ready-queue turn without waiting for epoll.
 */
void ASocketContext::requestQueueRetry()
{
    queueRetryRequested_ = true;
}

/**
 * @brief Returns and clears the pending ready-queue retry request.
 *
 * @return true when the context can continue processing immediately.
 */
bool ASocketContext::consumeQueueRetry()
{
    const bool requested = queueRetryRequested_;
    queueRetryRequested_ = false;
    return (requested);
}

//  ========== Setters & Getters ==========

/**
 * @brief Returns the underlying file descriptor.
 *
 * @return Socket or pipe file descriptor.
 */
int ASocketContext::getFd() const
{
	return (fd_);
}

/**
 * @brief Replaces the underlying file descriptor.
 *
 * @param fd New descriptor value.
 */
void ASocketContext::setFd(int fd)
{
	fd_ = fd;
}

/**
 * @brief Returns the last activity timestamp.
 *
 * @return Last activity time.
 */
std::time_t ASocketContext::getLastActivity() const
{
    return (lastActivity_);
}

/**
 * @brief Checks whether this context is queued for processing.
 *
 * @return true if queued.
 */
bool ASocketContext::isQueued() const
{
    return (isQueued_);
}

/**
 * @brief Sets the shared epoll file descriptor.
 *
 * @param epfd epoll instance descriptor.
 */
void ASocketContext::setEpollFd(int epfd)
{
    epfd_ = epfd;
}

/**
 * @brief Returns the shared epoll file descriptor.
 *
 * @return epoll instance descriptor.
 */
int ASocketContext::getEpollFd()
{
    return (epfd_);
}

/**
 * @brief Checks whether a context is still registered globally.
 *
 * @param ctx Context pointer to look up.
 *
 * @return true if the context is tracked.
 */
bool ASocketContext::isTracked(ASocketContext* ctx)
{
    return (contexts_.find(ctx) != contexts_.end());
}

/**
 * @brief Collects contexts that become timed out at the given time.
 *
 * @param now Current timestamp for timeout evaluation.
 *
 * @return Timed-out contexts marked for deletion.
 */
std::vector<ASocketContext*> ASocketContext::collectTimedOut(std::time_t now)
{
    std::vector<ASocketContext*> timedOut;
    std::vector<ASocketContext*> snapshot(contexts_.begin(), contexts_.end());

    for (std::vector<ASocketContext*>::iterator it = snapshot.begin();
         it != snapshot.end(); ++it)
    {
        ASocketContext* ctx = *it;
        if (!ctx || ctx->isMarkedForDeletion()) continue;

        ctx->handleTimeout(now);
        if (ctx->isMarkedForDeletion())
            timedOut.push_back(ctx);
    }

    return (timedOut);
}

/**
 * @brief Returns the listener runtime associated with this context.
 *
 * @return Listener runtime pointer, or NULL for CGI pipe contexts.
 */
core::ListenerRuntime* ASocketContext::getListener() const
{
	return (listener_);
}

/**
 * @brief Checks whether this context should be deleted.
 *
 * @return true if marked for deletion.
 */
bool ASocketContext::isMarkedForDeletion() const
{
    return (isClosed_);
}

// ============= Utility Methods =============

/**
 * @brief Marks this context for deletion after event processing.
 */
void ASocketContext::markForDeletion()
{
    isClosed_ = true;
}
