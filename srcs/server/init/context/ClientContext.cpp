#include <cstring>
#include <sys/epoll.h>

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
	// peer closed or socket error, close and cleanup
    if (events & (EPOLLHUP | EPOLLERR | EPOLLRDHUP))
    {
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
	while (true)
	{
		char buffer[BUFFER_SIZE];
		const ssize_t bytes = recv(fd_, buffer, sizeof(buffer), 0);

		if (bytes > 0)
		{
			onData(buffer, static_cast<size_t>(bytes));
			continue ;
		}

		if (bytes == 0) return (true);

        // ====== case: bytes < 0 ======

		if (errno == EINTR) continue;
		if (errno == EAGAIN || errno == EWOULDBLOCK) return (false);

		throw core::ServerError("recv", "", FATAL_HTTP_SERVER_ERROR, errno);
	}
}

void ClientContext::onData(const char* data, size_t len)
{
	conn_.feed(data, len);
	conn_.readingProcess();
}
