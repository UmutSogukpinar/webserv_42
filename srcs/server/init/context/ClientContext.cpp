// ===== Standard includes =====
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

ClientContext::ClientContext(
    int fd,
    core::ListenerRuntime * listener
)
    : ASocketContext(fd, listener),
    conn_(fd, listener)
{}

ClientContext::~ClientContext() {}


// ============= Event Handling =============

/**
 * @brief Handles epoll events for the client connection.
 *
 * This function is the main event dispatcher for a client socket. It first
 * checks whether the connection should be closed because of epoll-level
 * events, then handles readable and writable events in order.
 *
 * If the request has been fully received, the connection is updated to listen
 * for both read and write events so the response can be sent while still
 * detecting further socket activity.
 *
 * @param events The epoll event flags received for this client socket.
 */
void ClientContext::handleEvent(uint32_t events)
{
    if (shouldCloseFromEvents(events))
    {
        markForDeletion();
        return ;
    }

    if (handleReadEvent(events)) return ;

    if (conn_.doesRequestFinish())
        updateEvents(EPOLLIN | EPOLLOUT | EPOLLRDHUP);

    if (handleWriteEvent(events)) return ;
}

/**
 * @brief Checks whether epoll reported a connection-closing event.
 *
 * This function returns true when the socket has received a hang-up, an error,
 * or a peer shutdown event. These events indicate that the client connection
 * should no longer continue normal request/response processing.
 *
 * @param events The epoll event flags to inspect.
 *
 * @return true if the connection should be closed, false otherwise.
 */
bool ClientContext::shouldCloseFromEvents(uint32_t events) const
{
    return (events & (EPOLLHUP | EPOLLERR | EPOLLRDHUP));
}

/**
 * @brief Handles readable events for the client connection.
 *
 * This function reads incoming data when EPOLLIN is present. After reading,
 * it checks whether the full request has been received. If so, it starts
 * request processing.
 *
 * If EOF is reached before the request is complete, the function treats it as
 * an invalid connection state and throws a server error.
 *
 * @param events The epoll event flags received for this client socket.
 *
 * @return false because this function does not currently stop event handling
 *         by itself.
 *
 * @throws core::ServerError If EOF is reached before the request is complete.
 */

bool ClientContext::handleReadEvent(uint32_t events)
{
    if (!(events & EPOLLIN)) return (false);

    bool readEofReached = handleRead();

    if (conn_.doesRequestFinish())
    {
        process();
        return (false);
    }

    if (readEofReached) throw core::ServerError("", "", 0);

    return (false);
}

bool ClientContext::handleRead()
{
	while (true)
	{
		char buffer[BUFFER_SIZE];
		const ssize_t bytes = recv(fd_, buffer, sizeof(buffer), 0);

		if (bytes > 0)
		{
			conn_.feed(buffer, bytes);
			conn_.readingProcess();
			continue ;
		}

		if (bytes == 0) return (true);

        // ====== case: bytes < 0 ======

		if (errno == EINTR) continue;
		if (errno == EAGAIN || errno == EWOULDBLOCK) return (false);

		throw core::ServerError("recv", "", core::FATAL_HTTP_SERVER_ERROR, errno);
	}
}

bool ClientContext::handleWriteEvent(uint32_t events)
{
    if (!(events & EPOLLOUT)) return (false);

    bool peerClosed = handleWrite();
    if (peerClosed)
    {
        markForDeletion();
        return (true);
    }

    return (false);
}

// ! to be updated
bool ClientContext::handleWrite()
{
    static const char response[] =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/plain\r\n"
        "Content-Length: 12\r\n"
        "Connection: close\r\n"
        "\r\n"
        "Request OK!\n";

    ssize_t bytes = send(fd_, response, sizeof(response) - 1, 0);

    if (bytes <= 0) return (true);

    return (true);
}

// TODO: 
// bool ClientContext::handleWrite()
// {
//     while (true)
//     {
//         if (!conn_.hasPendingWriteData()) return (false);

//         const ssize_t bytes = send(
//             fd_,
//             conn_.getWriteBufferData(),
//             conn_.getWriteBufferSize(),
//             0
//         );

//         if (bytes > 0)
//         {
//             conn_.consumeWrittenBytes(static_cast<size_t>(bytes));
//             if (!conn_.hasPendingWriteData())
//             {
//                 conn_.writingProcess();
//                 return (false);
//             }
//             continue ;
//         }

//         if (bytes == 0) return (true);

// 		// ======== bytes < 0 case ========

//         if (errno == EINTR) continue;
//         if (errno == EAGAIN || errno == EWOULDBLOCK) return (false);
//         if (errno == EPIPE || errno == ECONNRESET) return (true);

//         throw core::ServerError("send", "", FATAL_HTTP_SERVER_ERROR, errno);
//     }
// }

void ClientContext::process()
{
    if (isClosed_)
    {
        markForDeletion();
        return ;
    }

    conn_.processRequest();
}

