// ===== Built-in includes =====
#include <sys/socket.h>
#include <sys/epoll.h>
#include <cstring>
#include <cerrno>
#include <iostream>

// ===== Custom includes =====
#include "utils.hpp"
#include "server/Server.hpp"
#include "server/exceptions/ServerError.hpp"
#include "server/context/ASocketContext.hpp"

// ============= Ctor & Dtor =============

ListenerContext::ListenerContext(
    int fd,
    core::ListenerRuntime* listener
) : ASocketContext(fd, listener) {}

ListenerContext::~ListenerContext() {}

// ============= Event Handling =============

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
 * Accepts a bounded number of connections per event. With level-triggered
 * epoll, the listening fd will be reported again if more clients are queued.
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
    static const int MAX_ACCEPTS_PER_EVENT = 16;
    int accepted = 0;

    while (g_running && accepted < MAX_ACCEPTS_PER_EVENT)
    {
        sockaddr_storage addr;
        socklen_t addrlen = sizeof(addr);

        int clientFd = accept(
            fd_,
            reinterpret_cast<sockaddr*>(&addr),
            &addrlen
        );

        if (clientFd < 0)
        {
            const int error = errno;

            switch (error)
            {
                case EINTR:
                    continue;

                case EAGAIN:
#if EWOULDBLOCK != EAGAIN
                case EWOULDBLOCK:
#endif
                    return;

                case ECONNABORTED:
                    continue;

                case EMFILE:
                case ENFILE:
                case ENOMEM:
                case ENOBUFS:
                    std::cerr << "accept resource error: "
                              << strerror(error)
                              << std::endl;
                    return;

                default:
                    std::cerr << "accept failed: "
                              << strerror(error)
                              << std::endl;
                    return;
            }
        }

        try
        {
            setupClient(epfd, clientFd);
            ++accepted;
        }
        catch (...)
        {
            close(clientFd);
            throw;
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
 * The socket is registered with EPOLLIN and EPOLLRDHUP using level-triggered
 * epoll. Remaining readable data will trigger another event.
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
    epoll_event ev = makeEpollEvent(EPOLLIN | EPOLLRDHUP, clientCtx);

    while (g_running)
    {
        if (epoll_ctl(epfd, EPOLL_CTL_ADD, clientFd, &ev) == 0) return ;

        if (errno == EINTR) continue;

        if (errno == EEXIST)
        {
            if (epoll_ctl(epfd, EPOLL_CTL_MOD, clientFd, &ev) == 0) return ;
            if (errno == EINTR) continue;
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
