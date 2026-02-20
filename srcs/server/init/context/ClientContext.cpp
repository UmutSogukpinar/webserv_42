#include <cstring>
#include <sys/epoll.h>

#include "utils.hpp"
#include "server/Server.hpp"
#include "server/exceptions/ServerError.hpp"
#include "server/context/ASocketContext.hpp"

// ============= Ctor & Dtor =============

ClientContext::ClientContext(
    int fd,
    http::ListenerRuntime * listener
)
    : ASocketContext(fd, listener),
    conn_(fd, listener, listener ? listener->getDefaultServer() : NULL)
{}

ClientContext::~ClientContext() {}


// ============= Event Handling =============

void ClientContext::handleEvent(uint32_t events) 
{
    if (events & (EPOLLHUP | EPOLLERR | EPOLLRDHUP))
    {
        // peer closed or socket error, close and cleanup
        markForDeletion();
        return ;
    }

    bool peerClosed;

	if (events & EPOLLIN)
	{
		peerClosed = handleRead();
		if (peerClosed)
		{
			markForDeletion();
			return ;
		}
	}

    if (events & EPOLLOUT)
	{
		peerClosed = handleWrite();
        if (peerClosed)
		{
			markForDeletion();
			return ;
		}
	}
}

bool ClientContext::handleRead()
{
	while (1)
	{
		char buffer[BUFFER_SIZE];
		const ssize_t bytes = recv(fd_, buffer, sizeof(buffer), 0);

		if (bytes > 0)
		{
			// append to input buffer / feed parser
			onData(buffer, static_cast<size_t>(bytes));
			continue ;
		}

        // peer closed connection gracefully
		if (bytes == 0) return (true);

        // ====== case: bytes < 0 ======

		if (errno == EINTR) continue;

		// drained all available data for now
		if (errno == EAGAIN || errno == EWOULDBLOCK) return (false);

		// critical socket error
		throw http::ServerError("recv", "", FATAL_HTTP_SERVER_ERROR, errno);
	}
}

void ClientContext::onData(const char* data, size_t len)
{
	conn_.feed(data, len);
	conn_.readingProcess();
}
