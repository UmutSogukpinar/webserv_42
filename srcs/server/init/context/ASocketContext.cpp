#include "server/context/ASocketContext.hpp"
#include "server/Server.hpp"
#include "server/exceptions/ServerError.hpp"
#include "utils.hpp"

#include <sys/epoll.h>
#include <sys/socket.h>

// * ===================== ASocketContext =====================

// init static variable
int ASocketContext::epfd_ = -1;

// Ctor
ASocketContext::ASocketContext(int fd): fd_(fd) {}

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

// * ===================== ListenerContext =====================

ListenerContext::ListenerContext(int fd) : ASocketContext(fd) {}

ListenerContext::~ListenerContext() {}

void ListenerContext::handleEvent(uint32_t events)
{
    if (!(events & EPOLLIN))
        return;

    const int epfd = ASocketContext::getEpollFd();
    if (epfd < 0)
        throw std::runtime_error("epfd is not initialized");

    while (g_running)
    {
        sockaddr_storage addr;
        socklen_t addrlen = sizeof(addr);

        int clientFd = accept(this->fd_, reinterpret_cast<sockaddr*>(&addr), &addrlen);

        if (clientFd < 0)
        {
            if (errno == EINTR) continue ;

            if (errno == EAGAIN || errno == EWOULDBLOCK) break ;

            // resource exhaustion is critical for server health
            if (errno == EMFILE || errno == ENFILE || errno == ENOMEM || errno == ENOBUFS)
                throw http::ServerError("accept", "", FATAL_HTTP_SERVER_ERROR, errno);

            // stop draining accepts this round
            perror("accept");
            break ;
        }

        setNonBlocking(clientFd);

        ASocketContext* client_ctx = new ClientContext(clientFd);

        epoll_event ev;
        std::memset(&ev, 0, sizeof(ev));
        ev.events = EPOLLIN | EPOLLET | EPOLLRDHUP;
        ev.data.ptr = client_ctx;

        while (g_running)
        {
            if (epoll_ctl(epfd, EPOLL_CTL_ADD, clientFd, &ev) == 0) break;

            if (errno == EINTR) continue;

            if (errno == EEXIST) // if fd already registered
            {
                if (epoll_ctl(epfd, EPOLL_CTL_MOD, clientFd, &ev) == 0) break;
            }

            // Critical epoll_ctl errors
            if (errno == ENOMEM || errno == EBADF || errno == EINVAL)
            {
                delete client_ctx;
                close(clientFd);
                throw http::ServerError("epoll_ctl(ADD/MOD)", "", FATAL_HTTP_SERVER_ERROR, errno);
            }

            perror("epoll_ctl: client_fd");
            delete client_ctx;
            close(clientFd);
            break ;
        }
    }
}

// * ===================== ClientContext =====================

ClientContext::ClientContext(int fd) : ASocketContext(fd) {}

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
	for (;;)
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
