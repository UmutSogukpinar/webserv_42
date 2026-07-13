#ifndef CLIENT_CONTEXT_HPP
# define CLIENT_CONTEXT_HPP

# include "ASocketContext.hpp"
# include "CgiContext.hpp"
# include "Connection.hpp"

class ClientContext : public ASocketContext
{
	private:
		Connection conn_;
		bool cgiRegistered_;
		std::time_t requestStartedAt_;
		std::time_t bodyStartedAt_;
		std::time_t writeStartedAt_;
		CgiContext* cgiInputCtx_;
		CgiContext* cgiOutputCtx_;

	public:
		ClientContext(int fd, core::ListenerRuntime* listener);
		~ClientContext();

		void handleEvent(uint32_t events);
		void handleTimeout(std::time_t now);
		bool handleRead();
		bool handleWrite();
		bool handleCgiInputEvent(uint32_t events);
		bool handleCgiOutputEvent(uint32_t events);
		bool hasImmediateCgiWork() const;
		bool handleCgiTimeout(CgiContextType type);
		void unregisterCgiContext(CgiContext* ctx, CgiContextType type);

	private:
		bool handleReadEvent(uint32_t events);
		bool handleWriteEvent(uint32_t events);
		bool shouldCloseFromEvents(uint32_t events) const;

		void process();
		void registerCgiContexts();
		void cleanupCgiContext(CgiContext*& ctx);
		void cleanupCgiContexts();
		void resetRequestTimers();
		void updateBodyTimer();
		void updateWriteTimer();
};

#endif
