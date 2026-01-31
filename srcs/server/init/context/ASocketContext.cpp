#include "server/context/ASocketContext.hpp"
#include "server/Server.hpp"

#include <sys/epoll.h>
#include <sys/socket.h>

// * ===================== ASocketContext =====================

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

// * ===================== ListenerContext =====================

ListenerContext::ListenerContext(int fd) : ASocketContext(fd) {}

ListenerContext::~ListenerContext() {}

void ListenerContext::handleEvent(uint32_t events)
{
    if (!(events & EPOLLIN)) return;

    while (true)
    {
        struct sockaddr_storage addr;
        socklen_t addrlen = sizeof(addr);
        
        int client_fd = accept(this->fd_, (struct sockaddr *)&addr, &addrlen);
        
        if (client_fd == -1) 
		{
            if (errno == EAGAIN || errno == EWOULDBLOCK) break;
            break; 
        }

        fcntl(client_fd, F_SETFL, O_NONBLOCK);

        ASocketContext* client_ctx = new ClientContext(client_fd);

        struct epoll_event ev;
        memset(&ev, 0, sizeof(ev));
        ev.events = EPOLLIN | EPOLLET | EPOLLRDHUP;
        ev.data.ptr = static_cast<void*>(client_ctx);

		// TODO: fix
        if (epoll_ctl(this->epfd_, EPOLL_CTL_ADD, client_fd, &ev) == -1) 
		{
            perror("epoll_ctl: client_fd");
            delete client_ctx;
            close(client_fd);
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
		// TODO: this->markForDeletion();
        return ;
    }

    if (events & EPOLLIN) 
	{
        char buffer[4096];
        ssize_t bytes = recv(fd_, buffer, sizeof(buffer), 0);

        if (bytes <= 0) 
		{
            return ;
        }
    }

    if (events & EPOLLOUT)
	{

    }
}
