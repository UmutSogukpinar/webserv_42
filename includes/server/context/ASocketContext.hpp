#ifndef ASOCKET_CONTEXT_HPP
# define ASOCKET_CONTEXT_HPP

# include "stdint.h"

namespace cfg  { class Server; }             // forward declare
namespace http { struct ListenerRuntime; }   // forward declare

class Connection
{
    int clientFd;
    http::ListenerRuntime* listener;
    cfg::Server* server;

	public:
	// =========== Ctor / Dtor ===========
		Connection();
		Connection(int clientFd, http::ListenerRuntime* listener, cfg::Server* server);
		~Connection();
};

class ASocketContext
{
	protected:
		bool isClosed_;
		int fd_;
		static int epfd_; 
		http::ListenerRuntime * listener_;

	public:
		// Destructor
		ASocketContext(int fd, http::ListenerRuntime * listener);
		void markForDeletion();
		virtual ~ASocketContext();
		virtual void handleEvent(uint32_t events) = 0;

		//  ========== Setters & Getters ==========

		int getFd() const;
		void setFd(int fd);

		static void setEpollFd(int epfd);
		static int getEpollFd();

		http::ListenerRuntime* getListener() const;

		bool isMarkedForDeletion() const;
};

class ListenerContext : public ASocketContext
{
	public:
		ListenerContext(int fd, http::ListenerRuntime * listener);
		~ListenerContext();

		void handleEvent(uint32_t events);

	private:
		void acceptDrain(int epfd);
		void setupClient(int epfd, int clientFd);
		void registerClientToEpoll(int epfd, int clientFd, ASocketContext* clientCtx);

};

class ClientContext : public ASocketContext
{
	private:
		Connection conn_;

	public:
		ClientContext(int fd, http::ListenerRuntime * listener);
		~ClientContext();
		
		void handleEvent(uint32_t events);
		bool handleRead();
		bool handleWrite();
};

#endif
