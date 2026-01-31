#ifndef ASOCKET_CONTEXT_HPP
# define ASOCKET_CONTEXT_HPP

# include "stdint.h"

class ASocketContext
{
	protected:
		int fd_;

	public:
		// Destructor
		ASocketContext(int fd);
		virtual ~ASocketContext();
		virtual void handleEvent(uint32_t events) = 0;

		//  ========== Setters & Getters ==========

		int getFd() const;
		void setFd(int fd);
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
};

#endif
