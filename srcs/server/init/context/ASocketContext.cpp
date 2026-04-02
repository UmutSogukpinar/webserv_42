// ======= Standard includes =======
#include <sys/epoll.h>
#include <sys/socket.h>
#include <cstring>
#include <cerrno>
#include <iostream>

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

// ===================== ListenerContext =====================

ListenerContext::ListenerContext(
    int fd, 
    core::ListenerRuntime* listener
) : ASocketContext(fd, listener) {}

ListenerContext::~ListenerContext() {}

/**
 * @brief Handles epoll events for the listening socket.
 *
 * When EPOLLIN is triggered, the accept queue is drained
 * and all pending client connections are accepted.
 *
 * @param events Bitmask of epoll events triggered for this socket.
 *
 * @throws std::runtime_error If the epoll file descriptor is not initialized.
 * @throws core::ServerError  If a fatal accept() error occurs.
 */
void ListenerContext::handleEvent(uint32_t events)
{
    if (!(events & EPOLLIN)) return ;

    const int epfd = ASocketContext::getEpollFd();
    if (epfd < 0) throw std::runtime_error("epfd is not initialized");

    acceptDrain(epfd);
}

/**
 * @brief Accepts all pending client connections.
 *
 * Because the server operates in edge-triggered mode (EPOLLET),
 * accept() must be called repeatedly until EAGAIN or EWOULDBLOCK.
 *
 * @param epfd Epoll file descriptor used to register new clients.
 *
 * @throws core::ServerError If accept() fails due to a fatal
 *                           resource error (EMFILE, ENFILE,
 *                           ENOMEM, ENOBUFS).
 * @throws std::exception    Propagates any unexpected error
 *                           during client setup.
 */
void ListenerContext::acceptDrain(int epfd)
{
    while (g_running)
    {
        sockaddr_storage addr;
        socklen_t addrlen = sizeof(addr);

        int clientFd = accept(
                    fd_,
                    reinterpret_cast<sockaddr*>(&addr), &addrlen
                );

        if (clientFd < 0)
        {
            if (errno == EINTR) continue;

            if (errno == EAGAIN || errno == EWOULDBLOCK) break;

            if (errno == EMFILE || errno == ENFILE
                || errno == ENOMEM || errno == ENOBUFS
            )
            {
                throw core::ServerError(
                    "accept", "", core::FATAL_HTTP_SERVER_ERROR, errno
                );
            }

            std::cerr << "accept failed: " << strerror(errno) << std::endl;
            break ;
        }

        try
        {
            setupClient(epfd, clientFd);
        }
        catch (...)
        {
            close(clientFd);
            throw ;
        }
    }
}

/**
 * @brief Initializes a newly accepted client connection.
 *
 * @param epfd Epoll file descriptor.
 * @param clientFd File descriptor of the accepted client socket.
 *
 * @throws core::ServerError If epoll registration fails.
 * @throws std::exception    Propagates any unexpected error
 *                           during client setup.
 */
void ListenerContext::setupClient(int epfd, int clientFd)
{
    setNonBlocking(clientFd);
    ASocketContext* clientCtx = new ClientContext(clientFd, listener_);

    try
    {
        registerClientToEpoll(epfd, clientFd, clientCtx);
    }
    catch (...)
    {
        delete clientCtx;
        throw ;
    }
}

/**
 * @brief Registers a client socket into the epoll instance.
 *
 * The socket is registered with EPOLLIN, EPOLLET, and EPOLLRDHUP
 * to enable edge-triggered reads and peer shutdown detection.
 *
 * @param epfd Epoll file descriptor.
 * @param clientFd Client socket file descriptor.
 * @param clientCtx Pointer to the client socket context.
 *
 * @throws core::ServerError If epoll_ctl() fails due to a fatal
 *                           error such as ENOMEM, EBADF, or EINVAL.
 */
void ListenerContext::registerClientToEpoll(
    int epfd,
    int clientFd,
    ASocketContext* clientCtx
)
{
    epoll_event ev;
    std::memset(&ev, 0, sizeof(ev));
    ev.events = EPOLLIN | EPOLLET | EPOLLRDHUP;
    ev.data.ptr = clientCtx;

    while (g_running)
    {
        if (epoll_ctl(epfd, EPOLL_CTL_ADD, clientFd, &ev) == 0) return ;

        if (errno == EINTR) continue;

        if (errno == EEXIST)
        {
            if (epoll_ctl(epfd, EPOLL_CTL_MOD, clientFd, &ev) == 0) return ;
            if (errno == EINTR) continue ; // ? need loop?
        }

        if (errno == ENOMEM || errno == EBADF || errno == EINVAL)
            throw core::ServerError(
                "epoll_ctl(ADD/MOD)", 
                "", 
                core::FATAL_HTTP_SERVER_ERROR, 
                errno
            );

        std::cerr << "epoll_ctl: client_fd: " << strerror(errno) << std::endl;
        return ;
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
