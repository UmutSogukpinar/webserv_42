#include <sys/epoll.h>

#include "server/Server.hpp"
#include "server/exceptions/ServerError.hpp"

extern std::ofstream g_accessLog;

void http::Server::serveLoop()
{
	struct epoll_event events[MAX_EVENTS];

	while (g_running)
	{
		// -1: wait until an action occurs
        int nfds = epoll_wait(epfd_, events, MAX_EVENTS, -1);

		if (nfds == -1)
		{
            if (errno == EINTR) continue; // if a signal occurs
            throw http::ServerError("epoll_wait"); // else
        }

		for (int i = 0; i < nfds; ++i)
        {
            int fd = events[i].data.fd;

            if (isListenSocket(fd))
            {
                handleNewConnection(fd);
            }
            else
            {
                handleClientData(events[i]);
            }
        }
	}
}

bool http::Server::isListenSocket(int fd)
{
	return (listenSockets_.find(fd) != listenSockets_.end());
}

void http::Server::handleNewConnection(int fd)
{
    struct sockaddr_storage clnt_addr;
    socklen_t addr_size = sizeof(clnt_addr);

    int clientFd = accept(fd, (struct sockaddr *)&clnt_addr, &addr_size);

    if (clientFd < 0) 
    {
        if (errno == EAGAIN || errno == EWOULDBLOCK) return ;
        throw http::ServerError("accept");
    }

    setNonBlocking(clientFd);

    struct epoll_event ev = {};
    ev.events = EPOLLIN;
    ev.data.fd = clientFd;

    if (epoll_ctl(epfd_, EPOLL_CTL_ADD, clientFd, &ev) < 0)
        throw http::ServerError("epoll_ctl (client add)");
}

void http::Server::handleClientData(struct epoll_event& event)
{
    int clientFd = event.data.fd;
    char buffer[4096]; // Veriyi geçici olarak tutacağımız yer

    // 1. Veriyi Oku
    ssize_t bytesRead = recv(clientFd, buffer, sizeof(buffer) - 1, 0);

    if (bytesRead <= 0) 
    {
        if (bytesRead == 0) 
        {
            g_accessLog << "Client disconnected (FD: " << clientFd << ")" 
                        << std::endl;
        } 
        else 
        {
             perror("recv error");
        }
        
        // Bağlantıyı temizle
        closeConnection(clientFd);
    } 
    else 
    {
        // 3. Veriyi İşle (HTTP Parsing)
        buffer[bytesRead] = '\0'; // String sonlandırıcı ekle
        std::string request(buffer);
        
        // Burada senin Request parser'ın devreye girer:
        // http::Response res = processRequest(request);
        
        // 4. Cevabı Gönder
        // send(clientFd, res.toString().c_str(), ...);
    }
}
