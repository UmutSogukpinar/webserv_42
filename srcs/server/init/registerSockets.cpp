// ===== Built-in includes =====
#include <sys/epoll.h>

// ===== Custom includes =====
#include "server/Server.hpp"
#include "server/context/ASocketContext.hpp"
#include "server/exceptions/ServerError.hpp"
#include <cstring>

// Function body declarations
static void add_listen_fd_to_epoll(int ep_fd, ASocketContext* ctx);

/**
 * @brief Registers all listening socket contexts to the epoll instance.
 *
 * Creates a ListenerContext for each listening socket file descriptor
 * owned by the server and registers it to the epoll instance with
 * EPOLLIN interest.
 *
 * Each listening socket is expected to:
 * - Be already created, bound, and listening.
 * - Be configured as non-blocking.
 *
 * Once registered, the event loop will receive EPOLLIN events when
 * incoming connection requests are ready to be accepted.
 *
 * @throws core::ServerError
 *         Thrown if adding any listening socket to epoll fails.
 */
void core::Server::registerListenSockets()
{
    std::map<int, ListenerRuntime*>::iterator node = fdToListener_.begin();

    for (; node != fdToListener_.end(); ++node)
    {
        int listenFd = node->first;
        ListenerRuntime* runtime = node->second;

        ListenerContext * ctx = new ListenerContext(listenFd, runtime);
        try
        {
            add_listen_fd_to_epoll(epfd_, ctx);
            ownedCtx_.push_back(ctx);
        }
        catch (const core::ServerError&)
        {
            delete ctx;
            throw ;
        }
    }
}

/**
 * @brief Registers a socket context to an epoll instance.
 *
 * Adds the file descriptor associated with the given socket context
 * to the epoll instance using EPOLL_CTL_ADD and EPOLLIN events.
 *
 * @param ep_fd
 *        The epoll file descriptor.
 *
 * @param ctx
 *        A pointer to an ASocketContext representing a listening socket.
 *
 * @throws core::ServerError
 *         Thrown if epoll_ctl fails while adding the file descriptor.
 */
static void add_listen_fd_to_epoll(int ep_fd, ASocketContext* ctx)
{
    struct epoll_event ev = {};
	std::memset(&ev, 0, sizeof(ev));

    ev.events = EPOLLIN;
    ev.data.ptr = static_cast<void*>(ctx);

    if (epoll_ctl(ep_fd, EPOLL_CTL_ADD, ctx->getFd(), &ev) < 0)
		throw core::ServerError("epoll_ctl");
}
