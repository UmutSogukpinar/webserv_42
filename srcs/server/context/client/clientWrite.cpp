// ===== Built-in includes =====
#include <sys/socket.h>
#include <sys/epoll.h>
#include <cerrno>

// ===== Custom includes =====
#include "server/context/client/ClientContext.hpp"
#include "server/exceptions/ServerError.hpp"
#include "constants/ServerConstants.hpp"

/**
 * @brief Handles writable epoll events for the client connection.
 *
 * @param events The epoll event flags received for this client socket.
 *
 * @return true if the context was marked for deletion, false otherwise.
 */
bool ClientContext::handleWriteEvent(uint32_t events)
{
    if (!(events & EPOLLOUT)) return (false);

    if (!handleWrite()) return (false);

    markForDeletion();
    return (true);
}

/**
 * @brief Flushes pending response bytes to the client socket.
 *
 * Each loop iteration delegates one send operation to sendResponseChunk().
 * Work is bounded so one client cannot monopolize the event loop.
 *
 * @return true if the peer closed or the response requires closing the socket.
 */
bool ClientContext::handleWrite()
{
    int writes = 0;

    while (writes < server_limits::MAX_WRITES_PER_EVENT)
    {
        if (!conn_.hasPendingWriteData())
            return (finishResponseWrite());

        const SendResult result = sendResponseChunk();

        if (result == SEND_CLOSED) return (true);
        if (result == SEND_BLOCKED) return (false);
        if (result == SEND_RETRY) continue ;

        ++writes;
        if (!conn_.hasPendingWriteData())
            return (finishResponseWrite());
    }

    if (conn_.hasPendingWriteData())
        requestQueueRetry();

    return (false);
}

/**
 * @brief Sends one chunk of the pending HTTP response.
 *
 * @return The send outcome used by handleWrite() to continue, retry, wait for
 * another writable event, or close the client context.
 *
 * @throws core::ServerError If send fails with a fatal socket error.
 */
ClientContext::SendResult ClientContext::sendResponseChunk()
{
    const bool sendsBuffer = conn_.hasOutput();
    const ssize_t bytes = sendsBuffer
        ? send(
            fd_,
            conn_.getWriteBufferData(),
            conn_.getWriteBufferSize(),
            0
        )
        : conn_.sendFileData(server_limits::FILE_SEND_CHUNK_SIZE);

    if (bytes > 0)
    {
        if (sendsBuffer)
            conn_.consumeWrittenBytes(static_cast<size_t>(bytes));
        return (SEND_PROGRESS);
    }

    if (bytes == 0) return (SEND_CLOSED);
    if (errno == EINTR) return (SEND_RETRY);
    if (errno == EAGAIN || errno == EWOULDBLOCK) return (SEND_BLOCKED);
    if (errno == EPIPE || errno == ECONNRESET) return (SEND_CLOSED);

    throw core::ServerError(
        sendsBuffer ? "send" : "sendfile",
        "",
        core::FATAL_HTTP_SERVER_ERROR,
        errno
    );
}

/**
 * @brief Finalizes a fully written response.
 *
 * Advances the HTTP connection state and restores read interest when the
 * keep-alive connection can accept another request.
 *
 * @return true if the connection must close, false for keep-alive reuse.
 */
bool ClientContext::finishResponseWrite()
{
    conn_.writingProcess();

    const bool shouldClose = conn_.wantsClose();
    if (!shouldClose)
        prepareNextRequest();

    return (shouldClose);
}
