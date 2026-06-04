// ======== System includes ========
#include <sys/epoll.h>
#include <cerrno>
#include <iostream>
#include <ctime>
#include <vector>

// ======== Custom includes ========
#include "../../includes/server/Server.hpp"
#include "../../includes/server/context/ASocketContext.hpp"
#include "../../includes/server/exceptions/ServerError.hpp"

// global variables
extern std::ofstream g_accessLog;

// forward declaration
static void deleteContext(ASocketContext* ctx);
static void deleteTimedOutContexts();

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
    static const int EPOLL_WAIT_TIMEOUT_MS = 1000;

    while (g_running)
    {
        int nfds = epoll_wait(
            epfd_,
            events,
            MAX_EVENTS,
            EPOLL_WAIT_TIMEOUT_MS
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

            try
            {
                ctx->handleEvent(events[i].events);
            }
            catch(const core::ServerError & e)
            {
                if (e.exitCode() == FATAL_HTTP_SERVER_ERROR) throw ;
                ctx->markForDeletion();
            }

            if (ctx->isMarkedForDeletion()) deleteContext(ctx);
        }

        deleteTimedOutContexts();
    }
}

// TODO: Check out the context are removed from vector after deleting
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
