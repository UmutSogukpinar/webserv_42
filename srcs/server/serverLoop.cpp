// ======== System includes ========
#include <sys/epoll.h>
#include <cerrno>
#include <iostream>
#include <ctime>
#include <vector>

// ======== Custom includes ========
#include "../../includes/server/Server.hpp"
#include "../../includes/server/context/ASocketContext.hpp"
#include "../../includes/server/context/ListenerContext.hpp"
#include "../../includes/server/exceptions/ServerError.hpp"
#include "../../includes/constants/ServerConstants.hpp"
#include "../../includes/utils/utils.hpp"

// forward declaration
static void deleteContext(ASocketContext* ctx);
static void deleteTimedOutContexts();
static long nowMs();

/**
 * @brief Runs the main epoll-based server event loop.
 *
 * The loop continues while the global server running flag is enabled. If
 * epoll_wait is interrupted by a signal, the loop continues normally. Other
 * epoll_wait errors are treated as fatal server errors.
 *
 * Contexts marked for deletion are removed and cleaned up after their event
 * has been handled.
 *
 * @throws core::ServerError If epoll_wait fails with a non-interrupt error,
 *                           or if a fatal server error occurs while handling
 *                           a socket event.
 */
void core::Server::serveLoop()
{
    struct epoll_event events[server_limits::MAX_EPOLL_EVENTS];

    while (g_running)
    {
        int waitTimeout = readyQueue_.empty()
            ? server_limits::EPOLL_WAIT_TIMEOUT_MS : 0;

        int nfds = epoll_wait(epfd_, events,
            server_limits::MAX_EPOLL_EVENTS, waitTimeout);

        if (nfds == fd::INVALID_EPFD)
        {
            if (errno == EINTR) continue;
            throw core::ServerError("epoll_wait");
        }

        for (int i = 0; i < nfds; ++i)
        {
            ASocketContext* ctx = static_cast<ASocketContext*>(events[i].data.ptr);
            if (!ASocketContext::isTracked(ctx)) continue;
            handleReadyContext(ctx, events[i].events);
        }

        processReadyQueue();
        deleteTimedOutContexts();
    }
}

/**
 * @brief Dispatches a ready epoll context to the right processing path.
 *
 * @param ctx Socket context reported as ready by epoll.
 * @param events epoll event mask associated with the context.
 *
 * @throws core::ServerError If a listener context raises a fatal server error.
 */
void core::Server::handleReadyContext(
    ASocketContext* ctx,
    uint32_t events
)
{
    if (isListenerContext(ctx))
    {
        try
        {
            ctx->handleEvent(events);
        }
        catch(const core::ServerError& e)
        {
            if (e.exitCode() == core::FATAL_HTTP_SERVER_ERROR) throw ;
            ctx->markForDeletion();
        }

        if (ctx->isMarkedForDeletion())
            deleteContext(ctx);

        return ;
    }

    enqueueContext(ctx, events);
}

/**
 * @brief Checks whether a socket context owns a listening socket.
 *
 * @param ctx Socket context to inspect.
 *
 * @return true when the context is a ListenerContext.
 */
bool core::Server::isListenerContext(ASocketContext* ctx) const
{
    return (dynamic_cast<ListenerContext*>(ctx) != NULL);
}

/**
 * @brief Queues a ready context for deferred event processing.
 *
 * Client and CGI descriptors use EPOLLONESHOT, so the descriptor remains
 * registered but disabled until rearmEpoll() is called.
 *
 * @param ctx Socket context reported as ready by epoll.
 * @param events epoll event mask associated with the context.
 */
void core::Server::enqueueContext(
    ASocketContext* ctx,
    uint32_t events
)
{
    if (!ctx || ctx->isQueued() || ctx->isMarkedForDeletion()) return ;

    ctx->setQueued(true);
    readyQueue_.push_back(std::make_pair(ctx, events));
}

/**
 * @brief Processes queued socket events for a bounded amount of CPU time.
 *
 * Each context handles its event and is either deleted or rearmed in epoll.
 * The time slice prevents a large ready queue from starving fresh epoll events.
 *
 * @throws core::ServerError If a context raises a fatal server error.
 */
void core::Server::processReadyQueue()
{
    const long startedAt = nowMs();

    while (!readyQueue_.empty() && g_running)
    {
        std::pair<ASocketContext*, uint32_t> item = readyQueue_.front();
        readyQueue_.pop_front();

        ASocketContext* ctx = item.first;
        if (!ASocketContext::isTracked(ctx)) continue;
        if (ctx->isMarkedForDeletion())
        {
            deleteContext(ctx);
            continue;
        }

        try
        {
            ctx->handleEvent(item.second);
        }
        catch(const core::ServerError & e)
        {
            if (e.exitCode() == core::FATAL_HTTP_SERVER_ERROR) throw ;
            ctx->markForDeletion();
        }

        if (ctx->isMarkedForDeletion())
            deleteContext(ctx);
        else if (ctx->consumeQueueRetry())
            readyQueue_.push_back(item);
        else
            ctx->rearmEpoll();

        if (nowMs() - startedAt >= server_limits::QUEUE_TIMESLICE_MS)
            return ;
    }
}

/**
 * @brief Returns elapsed CPU time for the current process in milliseconds.
 *
 * @return Process CPU time converted to milliseconds.
 */
static long nowMs()
{
    return (std::clock() * 1000L / CLOCKS_PER_SEC);
}

/**
 * @brief Safely removes and destroys a socket context.
 *
 * @param ctx Pointer to the ASocketContext to be deleted.
 *
 **/
static void deleteContext(ASocketContext* ctx)
{
    if (ctx == NULL) return ;

    int fd = ctx->getFd();

    if (fd >= 0)
    {
        epoll_ctl(ASocketContext::getEpollFd(), EPOLL_CTL_DEL, fd, NULL);
        close(fd);
    }

    delete ctx;
}

/**
 * @brief Deletes contexts whose inactivity timeout has expired.
 */
static void deleteTimedOutContexts()
{
    std::vector<ASocketContext*> timedOut =
        ASocketContext::collectTimedOut(std::time(NULL));

    std::vector<ASocketContext*>::iterator ctxIt = timedOut.begin();
    for (; ctxIt != timedOut.end(); ++ctxIt)
    {
        deleteContext(*ctxIt);
    }
}
