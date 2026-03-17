// ===== Standard includes =====
#include <sys/socket.h>
#include <sys/epoll.h>
#include <cstring>
#include <cerrno>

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
    conn_(fd, listener, listener ? listener->getDefaultServer() : NULL)
{}

ClientContext::~ClientContext() {}


// ============= Event Handling =============

void ClientContext::handleEvent(uint32_t events)
{
    if (shouldCloseFromEvents(events))
    {
        markForDeletion();
        return ;
    }

    if (handleReadEvent(events)) return ;

    if (handleWriteEvent(events)) return ;
}

bool ClientContext::shouldCloseFromEvents(uint32_t events) const
{
    return (events & (EPOLLHUP | EPOLLERR | EPOLLRDHUP));
}

bool ClientContext::handleReadEvent(uint32_t events)
{
    bool peerClosed;

    if (!(events & EPOLLIN)) return (false);

    peerClosed = handleRead();
    if (peerClosed)
    {
        markForDeletion();
        return (true);
    }

    if (processReadyRequest()) return (true);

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
    bool peerClosed;

    if (!(events & EPOLLOUT)) return (false);

    peerClosed = handleWrite();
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
        "Content-Length: 14\r\n"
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

bool ClientContext::processReadyRequest()
{
    // if (!conn_.isRequestReady())
    //     return (false);

    // processRequest();
    // if (conn_.mustClose())
    // {
    //     markForDeletion();
    //     return (true);
    // }
    return (true);
}

// ================ Getter & Setter ================
