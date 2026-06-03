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

// Ctor
ASocketContext::ASocketContext(
    int fd, 
    core::ListenerRuntime* listener
)
    : listener_(listener), fd_(fd), isClosed_(false) {}

// Destructor
ASocketContext::~ASocketContext() {}


/**
 * @brief Updates the epoll interest mask for this socket context.
 *
 * @param newEvents New epoll event mask to monitor
 *        (e.g. EPOLLIN | EPOLLRDHUP or EPOLLIN | EPOLLOUT | EPOLLRDHUP).
 *
 * @throws core::ServerError If epoll_ctl() fails while updating the socket.
 */
void    ASocketContext::updateEvents(uint32_t newEvents)
{
    struct epoll_event ev;

    std::memset(&ev, 0, sizeof(ev));
    ev.events = newEvents;
    ev.data.ptr = this;
    if (epoll_ctl(getEpollFd(), EPOLL_CTL_MOD, fd_, &ev) == -1)
    {
        throw core::ServerError("epoll_ctl", 
            "", 
            core::FATAL_HTTP_SERVER_ERROR, 
            errno
        );
    }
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

void ASocketContext::setEpollFd(int epfd)
{
    epfd_ = epfd;
}

int ASocketContext::getEpollFd()
{
    return (epfd_);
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
