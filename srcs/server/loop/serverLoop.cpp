#include <sys/epoll.h>

#include "server/Server.hpp"
#include "server/context/ASocketContext.hpp"
#include "server/exceptions/ServerError.hpp"

extern std::ofstream g_accessLog;

void http::Server::serveLoop()
{
    struct epoll_event events[MAX_EVENTS];

    while (g_running)
    {
        int nfds = epoll_wait(epfd_, events, MAX_EVENTS, -1);

        if (nfds == -1)
        {
            if (errno == EINTR) continue;
            throw http::ServerError("epoll_wait");
        }

        for (int i = 0; i < nfds; ++i)
        {
            ASocketContext* ctx = static_cast<ASocketContext*>(events[i].data.ptr);
            try
            {
                ctx->handleEvent(events[i].events);
            }
            catch(const http::ServerError & e)
            {
                if (e.appCode() == FATAL_HTTP_SERVER_ERROR)
                    throw ;
            }
            
        }
    }
}
