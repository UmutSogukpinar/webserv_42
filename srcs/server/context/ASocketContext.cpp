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
    core::ListenerRuntime* listener
)
    : listener_(listener),
      fd_(fd),
      isClosed_(false),
      lastActivity_(std::time(NULL)),
      eventMask_(0),
      isInEpoll_(false),
      isQueued_(false)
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
 *
 * @throws core::ServerError If epoll_ctl() fails while updating the socket.
 */
void ASocketContext::updateEvents(uint32_t newEvents)
{
    eventMask_ = newEvents;
    if (fd_ < 0 || isQueued_) return ;

    struct epoll_event ev = makeEpollEvent(newEvents, this);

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

void ASocketContext::suspendFromEpoll()
{
    if (fd_ < 0 || !isInEpoll_) return ;

    epoll_ctl(getEpollFd(), EPOLL_CTL_DEL, fd_, NULL);
    isInEpoll_ = false;
}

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

void ASocketContext::handleTimeout(std::time_t) {}

void ASocketContext::touch()
{
    lastActivity_ = std::time(NULL);
}

void ASocketContext::setQueued(bool queued)
{
    isQueued_ = queued;
}

//  ========== Setters & Getters ==========

int ASocketContext::getFd() const
{
	return (fd_);
}

void ASocketContext::setFd(int fd)
{
	fd_ = fd;
}

std::time_t ASocketContext::getLastActivity() const
{
    return (lastActivity_);
}

bool ASocketContext::isQueued() const
{
    return (isQueued_);
}

void ASocketContext::setEpollFd(int epfd)
{
    epfd_ = epfd;
}

int ASocketContext::getEpollFd()
{
    return (epfd_);
}

bool ASocketContext::isRegistered(ASocketContext* ctx)
{
    return (contexts_.find(ctx) != contexts_.end());
}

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

core::ListenerRuntime* ASocketContext::getListener() const
{
	return (listener_);
}

bool ASocketContext::isMarkedForDeletion() const
{
    return (isClosed_);
}

// ============= Utility Methods =============

void ASocketContext::markForDeletion()
{
    isClosed_ = true;
}
