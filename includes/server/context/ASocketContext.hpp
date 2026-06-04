#ifndef ASOCKET_CONTEXT_HPP
# define ASOCKET_CONTEXT_HPP

// ======= Built-in includes =======
# include <sys/types.h>
# include <ctime>
# include <set>
# include <vector>

// ======= Custom includes =======
# include "../../http/Response.hpp"
# include "../../http/Request.hpp"
# include "Connection.hpp"

// ========== used constants ==========

namespace http
{
	static const std::size_t HEADER_BUFFER_SIZE = 8192; // 8 KB
	static const std::size_t MAX_BODY_SIZE = 10485760;	// 10 MB

	static const char HEADER_END[] = "\r\n\r\n";
}

// ===== forward declaration =====

namespace core { class ListenerRuntime;}

class ASocketContext
{
	protected:

		static int epfd_;
		static std::set<ASocketContext*> contexts_;

		core::ListenerRuntime *listener_;
		int fd_;
		bool isClosed_;
		std::time_t lastActivity_;
		uint32_t eventMask_;
		bool isInEpoll_;
		bool isQueued_;

	public:
		// ======== Ctor & Dtor ========
		ASocketContext(int fd, core::ListenerRuntime *listener);
		virtual ~ASocketContext();

		// ======== Member functions ========
		virtual void handleEvent(uint32_t events) = 0;
		virtual void handleTimeout(std::time_t now);
		void updateEvents(uint32_t newEvents);
		void suspendFromEpoll();
		void rearmEpoll();
		void markForDeletion();
		void touch();
		void setQueued(bool queued);

		//  ========== Setters & Getters ==========

		int getFd() const;
		void setFd(int fd);
		std::time_t getLastActivity() const;
		bool isQueued() const;

		static void setEpollFd(int epfd);
		static int getEpollFd();
		static bool isRegistered(ASocketContext* ctx);
		static std::vector<ASocketContext*> collectTimedOut(std::time_t now);

		core::ListenerRuntime *getListener() const;

		bool isMarkedForDeletion() const;
};

class ListenerContext : public ASocketContext
{
	public:
		ListenerContext(int fd, core::ListenerRuntime *listener);
		~ListenerContext();

		void handleEvent(uint32_t events);

	private:
		void acceptDrain(int epfd);
		void setupClient(int epfd, int clientFd);
		void registerClientToEpoll(
			int epfd,
			int clientFd,
			ASocketContext *clientCtx);
};

enum CgiContextType
{
	CGI_INPUT_CONTEXT,
	CGI_OUTPUT_CONTEXT
};

class CgiContext;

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
		ClientContext(int fd, core::ListenerRuntime *listener);
		~ClientContext();

		void handleEvent(uint32_t events);
		void handleTimeout(std::time_t now);
		bool handleRead();
		bool handleWrite();
		bool handleCgiInputEvent(uint32_t events);
		bool handleCgiOutputEvent(uint32_t events);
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
