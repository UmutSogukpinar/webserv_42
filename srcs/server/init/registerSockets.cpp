// ===== Built-in includes =====
#include <sys/epoll.h>
#include <cstring>

// ===== Custom includes =====
#include "server/Server.hpp"
#include "server/context/ASocketContext.hpp"
#include "server/exceptions/ServerError.hpp"

// forwrad function declaration
static void add_listen_fd_to_epoll(int ep_fd, ASocketContext* ctx);

/**
 * @brief Registers all listening socket contexts to the epoll instance.
 *
 * @throws core::ServerError
 *         Thrown if adding any listening socket to epoll fails.
 */
void core::Server::registerListenSockets()
{
    std::map<int, ListenerRuntime>::iterator node = fdToListener_.begin();
    for (; node != fdToListener_.end(); ++node)
    {
        int listenFd = node->first;
        ListenerRuntime* listenerRunTimeObj = &node->second;

        ListenerContext * ctx = new ListenerContext(listenFd, listenerRunTimeObj);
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
 * @param ep_fd The epoll file descriptor.
 *
 * @param ctx A pointer to an ASocketContext representing a listening socket.
 *
 * @throws core::ServerError
 *         Thrown if epoll_ctl fails while adding the file descriptor.
 */
static void add_listen_fd_to_epoll(int ep_fd, ASocketContext* ctx)
{
    (void)ep_fd;
    ctx->updateEvents(EPOLLIN);
}
