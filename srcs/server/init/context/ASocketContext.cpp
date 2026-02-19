#include "server/context/ASocketContext.hpp"
#include "server/Server.hpp"
#include "server/exceptions/ServerError.hpp"
#include "utils.hpp"

#include <sys/epoll.h>
#include <sys/socket.h>
#include <cstring>

// * ===================== ASocketContext =====================

// init static variable
int ASocketContext::epfd_ = -1;

// Ctor
ASocketContext::ASocketContext(
    int fd, 
    http::ListenerRuntime * listener
)
    : fd_(fd), listener_(listener), isClosed_(false) {}

// Destructor
ASocketContext::~ASocketContext() {}

//  ========== Setters & Getters ==========

int ASocketContext::getFd() const
{
	return (fd_);
}

void ASocketContext::setFd(int fd)
{
	fd_ = fd;
}

void ASocketContext::setEpollFd(int epfd)
{
    epfd_ = epfd;
}

int ASocketContext::getEpollFd()
{
    return (epfd_);
}

http::ListenerRuntime* ASocketContext::getListener() const
{
	return (listener_);
}

bool ASocketContext::isMarkedForDeletion() const
{
    return (isClosed_);
}

// ============= Utility Methods =============

void ASocketContext::markForDeletion()
{
    isClosed_ = true;
}

// * ===================== ListenerContext =====================

ListenerContext::ListenerContext(
    int fd, 
    http::ListenerRuntime * listener
) : ASocketContext(fd, listener) {}

ListenerContext::~ListenerContext() {}


void ListenerContext::handleEvent(uint32_t events)
{
    if (!(events & EPOLLIN)) return ;

    const int epfd = ASocketContext::getEpollFd();
    if (epfd < 0) throw std::runtime_error("epfd is not initialized");

    acceptDrain(epfd);
}

void ListenerContext::acceptDrain(int epfd)
{
    while (g_running)
    {
        sockaddr_storage addr;
        socklen_t addrlen = sizeof(addr);

        int clientFd = accept(this->fd_, reinterpret_cast<sockaddr*>(&addr), &addrlen);

        if (clientFd < 0)
        {
            if (errno == EINTR) continue;

            if (errno == EAGAIN || errno == EWOULDBLOCK) break;

            if (errno == EMFILE || errno == ENFILE || errno == ENOMEM || errno == ENOBUFS)
                throw http::ServerError("accept", "", FATAL_HTTP_SERVER_ERROR, errno);

            perror("accept");
            break;
        }

        try
        {
            setupClient(epfd, clientFd);
        }
        catch (...)
        {
            close(clientFd);
            throw;
        }
    }
}

void ListenerContext::setupClient(int epfd, int clientFd)
{
    setNonBlocking(clientFd);

    ASocketContext* clientCtx = new ClientContext(clientFd, listener_);

    try
    {
        registerClientToEpoll(epfd, clientFd, clientCtx);
    }
    catch (...)
    {
        delete clientCtx;
        throw ;
    }
}

void ListenerContext::registerClientToEpoll(int epfd, int clientFd, ASocketContext* clientCtx)
{
    epoll_event ev;
    std::memset(&ev, 0, sizeof(ev));
    ev.events = EPOLLIN | EPOLLET | EPOLLRDHUP;
    ev.data.ptr = clientCtx;

    while (g_running)
    {
        if (epoll_ctl(epfd, EPOLL_CTL_ADD, clientFd, &ev) == 0) return;

        if (errno == EINTR) continue;

        if (errno == EEXIST)
        {
            if (epoll_ctl(epfd, EPOLL_CTL_MOD, clientFd, &ev) == 0) return;
            if (errno == EINTR) continue;
        }

        if (errno == ENOMEM || errno == EBADF || errno == EINVAL)
            throw http::ServerError("epoll_ctl(ADD/MOD)", "", FATAL_HTTP_SERVER_ERROR, errno);

        perror("epoll_ctl: client_fd");
        return ;
    }

}

// * ===================== ClientContext =====================

ClientContext::ClientContext(
    int fd,
    http::ListenerRuntime * listener
)
    : ASocketContext(fd, listener),
    conn_(fd, listener, listener ? listener->getDefaultServer() : NULL)
{}

ClientContext::~ClientContext() {}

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
		char buffer[4096];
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
