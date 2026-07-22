// ===== Built-in includes =====
#include <sys/socket.h>
#include <sys/epoll.h>
#include <cerrno>
#include <ctime>

// ===== Custom includes =====
#include "server/context/client/ClientContext.hpp"
#include "server/exceptions/ServerError.hpp"
#include "constants/ServerConstants.hpp"

/**
 * @brief Handles readable epoll events for the client connection.
 *
 * Request processing remains in ClientContext::handleEvent() and runs after
 * this read phase has completed.
 *
 * @param events The epoll event flags received for this client socket.
 *
 * @return true if the peer closed the socket, false otherwise.
 */
bool ClientContext::handleReadEvent(uint32_t events)
{
    if (!(events & EPOLLIN)) return (false);

    return (handleRead());
}

/**
 * @brief Drains readable bytes from the client socket into the connection.
 *
 * Reads up to a bounded number of chunks so one busy client cannot monopolize
 * the event loop.
 *
 * @return true if the peer closed the socket, false otherwise.
 *
 * @throws core::ServerError If recv fails with a fatal socket error.
 */
bool ClientContext::handleRead()
{
    int reads = 0;

    while (reads < server_limits::MAX_READS_PER_EVENT)
    {
        char buffer[BUFFER_SIZE];
        const ssize_t bytes = recv(fd_, buffer, sizeof(buffer), 0);

        if (bytes > 0)
        {
            if (requestStartedAt_ == 0)
                requestStartedAt_ = std::time(NULL);
            ++reads;
            conn_.feed(buffer, bytes);
            conn_.readingProcess();
            updateBodyTimer();

            if (conn_.doesRequestFinish())
                return (false);

            continue ;
        }

        if (bytes == 0) return (true);
        if (errno == EINTR) continue ;
        if (errno == EAGAIN || errno == EWOULDBLOCK) return (false);

        throw core::ServerError(
            "recv",
            "",
            core::FATAL_HTTP_SERVER_ERROR,
            errno
        );
    }

    if (!conn_.doesRequestFinish())
        requestQueueRetry();

    return (false);
}
