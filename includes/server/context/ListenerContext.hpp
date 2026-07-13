#ifndef LISTENER_CONTEXT_HPP
# define LISTENER_CONTEXT_HPP

# include "ASocketContext.hpp"

class ListenerContext : public ASocketContext
{
	public:
		ListenerContext(int fd, core::ListenerRuntime* listener);
		~ListenerContext();

		void handleEvent(uint32_t events);

	private:
		void acceptDrain(int epfd);
		void setupClient(int epfd, int clientFd);
		void registerClientToEpoll(
			int epfd,
			int clientFd,
			ASocketContext* clientCtx);
};

#endif
