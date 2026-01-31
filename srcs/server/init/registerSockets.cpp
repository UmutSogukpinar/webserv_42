#include <sys/epoll.h>

// ===== Custom includes =====
#include "server/Server.hpp"
#include "server/exceptions/SocketError.hpp"

// Function body declarations
static void add_listen_fd_to_epoll(int ep_fd, int listenSocketFd);

/**
 * @brief Registers all listening sockets to the epoll instance.
 *
 * Iterates over the server's listening socket file descriptors and
 * registers each of them to the epoll instance using EPOLLIN.
 *
 * These sockets are expected to be:
 * - Already created and bound.
 * - Put into listening state via listen().
 * - Configured as non-blocking.
 *
 * After registration, the event loop can monitor incoming
 * connection requests on all configured listening sockets.
 *
 * @throws SocketError
 *         Thrown if registering any listening socket to epoll fails.
 */
void http::Server::register_listen_sockets()
{
    std::vector<int>::iterator listenSocketFd = listenSockets_.begin();

    for (; listenSocketFd != listenSockets_.end(); ++listenSocketFd)
    {
        add_listen_fd_to_epoll(epfd_, *listenSocketFd);
    }
}

/**
 * @brief Adds a listening socket file descriptor to an epoll instance.
 *
 *
 * @param ep_fd
 *        The epoll file descriptor returned by epoll_create or epoll_create1.
 *
 * @param listenSocketFd
 *        A file descriptor referring to a listening socket.
 *
 * @throws SocketError
 *         Thrown if epoll_ctl fails while adding the socket to epoll.
 */
static void add_listen_fd_to_epoll(int ep_fd, int listenSocketFd)
{
    struct epoll_event ev = {};

    ev.events = EPOLLIN;
    ev.data.fd = listenSocketFd;

    if (epoll_ctl(ep_fd, EPOLL_CTL_ADD, listenSocketFd, &ev) < 0)
		throw SocketError("epoll_ctl");
}
