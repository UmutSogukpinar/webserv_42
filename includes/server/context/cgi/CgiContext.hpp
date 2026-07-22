#ifndef CGI_CONTEXT_HPP
# define CGI_CONTEXT_HPP

# include "server/context/ASocketContext.hpp"

class ClientContext;

enum CgiContextType
{
	CGI_INPUT_CONTEXT,
	CGI_OUTPUT_CONTEXT
};

class CgiContext : public ASocketContext
{
	private:
		ClientContext* client_;
		CgiContextType type_;

	public:
		CgiContext(
			int fd,
			ClientContext* client,
			CgiContextType type);
		~CgiContext();

		void handleEvent(uint32_t events);
		void handleTimeout(std::time_t now);
		void detachClient();
};

#endif
