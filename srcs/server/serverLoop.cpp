// ======== System includes ========
#include <sys/epoll.h>
#include <cerrno>
#include <iostream>
#include <ctime>
#include <vector>
#include <deque>
#include <utility>
#include <sys/time.h>

// ======== Custom includes ========
#include "../../includes/server/Server.hpp"
#include "../../includes/server/context/ASocketContext.hpp"
#include "../../includes/server/exceptions/ServerError.hpp"

// global variables
extern std::ofstream g_accessLog;

// forward declaration
static void deleteContext(ASocketContext* ctx);
static void deleteTimedOutContexts();
static void enqueueContext(
    std::deque<std::pair<ASocketContext*, uint32_t> >& readyQueue,
    ASocketContext* ctx,
    uint32_t events
);
static void processReadyQueue(
    std::deque<std::pair<ASocketContext*, uint32_t> >& readyQueue
);
static long nowMs();

/**
 * @brief Runs the main epoll-based server event loop.
 *
 * The loop continues while the global server running flag is enabled. If
 * epoll_wait is interrupted by a signal, the loop continues normally. Other
 * epoll_wait errors are treated as fatal server errors.
 *
 * For each ready event, the corresponding socket context handles the event
 * itself. Non-fatal ServerError exceptions cause the context to be marked for
 * deletion, while fatal server errors are rethrown.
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
    struct epoll_event events[MAX_EVENTS];
    std::deque<std::pair<ASocketContext*, uint32_t> > readyQueue;
    static const int EPOLL_WAIT_TIMEOUT_MS = 500;

    while (g_running)
    {
        int waitTimeout = readyQueue.empty() ? EPOLL_WAIT_TIMEOUT_MS : 0;
        int nfds = epoll_wait(
            epfd_,
            events,
            MAX_EVENTS,
            waitTimeout
        );

        if (nfds == fd::INVALID_EPFD)
        {
            if (errno == EINTR) continue;
            throw core::ServerError("epoll_wait");
        }

        for (int i = 0; i < nfds; ++i)
        {
            ASocketContext* ctx = static_cast<ASocketContext*>(events[i].data.ptr);
            if (!ASocketContext::isRegistered(ctx)) continue;
            enqueueContext(readyQueue, ctx, events[i].events);
        }

        processReadyQueue(readyQueue);
        deleteTimedOutContexts();
    }
}

static void enqueueContext(
    std::deque<std::pair<ASocketContext*, uint32_t> >& readyQueue,
    ASocketContext* ctx,
    uint32_t events
)
{
    if (!ctx || ctx->isQueued() || ctx->isMarkedForDeletion()) return ;

    ctx->suspendFromEpoll();
    ctx->setQueued(true);
    readyQueue.push_back(std::make_pair(ctx, events));
}

static void processReadyQueue(
    std::deque<std::pair<ASocketContext*, uint32_t> >& readyQueue
)
{
    static const long QUEUE_TIMESLICE_MS = 500;
    const long startedAt = nowMs();

    while (!readyQueue.empty() && g_running)
    {
        std::pair<ASocketContext*, uint32_t> item = readyQueue.front();
        readyQueue.pop_front();

        ASocketContext* ctx = item.first;
        if (!ASocketContext::isRegistered(ctx)) continue;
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
        else
            ctx->rearmEpoll();

        if (nowMs() - startedAt >= QUEUE_TIMESLICE_MS)
            return ;
    }
}

static long nowMs()
{
    timeval tv;

    gettimeofday(&tv, NULL);
    return (tv.tv_sec * 1000L + tv.tv_usec / 1000L);
}

/**
 * @brief Safely removes and destroys a socket context.
 *
 * ASocketContext removes itself from the global context registry in its
 * destructor, so deleting here also drops it from timeout tracking.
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
