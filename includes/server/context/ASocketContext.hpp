#ifndef ASOCKET_CONTEXT_HPP
# define ASOCKET_CONTEXT_HPP

# include "stdint.h"

class ASocketContext
{
	protected:
		int fd_;
		static int epfd_; 

	public:
		// Destructor
		ASocketContext(int fd);
		virtual ~ASocketContext();
		virtual void handleEvent(uint32_t events) = 0;

		//  ========== Setters & Getters ==========

		int getFd() const;
		void setFd(int fd);

		static void setEpollFd(int epfd);
		static int getEpollFd();
};

class ListenerContext : public ASocketContext
{
	public:
		ListenerContext(int fd);
		~ListenerContext();

		void handleEvent(uint32_t events);
};

class ClientContext : public ASocketContext
{
	public:
		ClientContext(int fd);
		~ClientContext();
		
		void handleEvent(uint32_t events);
		bool handleRead();
		bool handleWrite();
};

#endif
