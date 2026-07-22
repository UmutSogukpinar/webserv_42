#ifndef LISTENER_CONTEXT_HPP
# define LISTENER_CONTEXT_HPP

# include "server/context/ASocketContext.hpp"

class ListenerContext : public ASocketContext
{
	public:
		ListenerContext(int fd, core::ListenerRuntime* listener);
		~ListenerContext();

		void handleEvent(uint32_t events);

	private:
		void acceptDrain();
		void setupClient(int clientFd);
		void registerClientToEpoll(ASocketContext* clientCtx);
};

#endif
