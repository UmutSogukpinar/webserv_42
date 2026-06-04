#ifndef ASOCKET_CONTEXT_HPP
# define ASOCKET_CONTEXT_HPP

// ======= Built-in includes =======
# include <sys/types.h>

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

		core::ListenerRuntime *listener_;
		int fd_;
		bool isClosed_;

	public:
		// ======== Ctor & Dtor ========
		ASocketContext(int fd, core::ListenerRuntime *listener);
		virtual ~ASocketContext();

		// ======== Member functions ========
		virtual void handleEvent(uint32_t events) = 0;
		void updateEvents(uint32_t newEvents);
		void markForDeletion();

		//  ========== Setters & Getters ==========

		int getFd() const;
		void setFd(int fd);

		static void setEpollFd(int epfd);
		static int getEpollFd();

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

class ClientContext : public ASocketContext
{
	private:
		Connection conn_;
		bool cgiRegistered_;

	public:
		ClientContext(int fd, core::ListenerRuntime *listener);
		~ClientContext();

		void handleEvent(uint32_t events);
		bool handleRead();
		bool handleWrite();
		bool handleCgiInputEvent(uint32_t events);
		bool handleCgiOutputEvent(uint32_t events);



	private:
		bool handleReadEvent(uint32_t events);
		bool handleWriteEvent(uint32_t events);
		bool shouldCloseFromEvents(uint32_t events) const;

		void process();
		void registerCgiContexts();


};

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
};

#endif
