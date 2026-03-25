#ifndef ASOCKET_CONTEXT_HPP
#define ASOCKET_CONTEXT_HPP

// ======= Standard includes =======
#include <sys/types.h>

// ======= Custom includes =======
#include "../../http/Response.hpp"
#include "../../http/Request.hpp"

namespace http
{
	static const std::size_t HEADER_BUFFER_SIZE = 8192; // 8 KB
	static const std::size_t MAX_BODY_SIZE = 10485760;	// 10 MB

	static const char HEADER_END[] = "\r\n\r\n";
}

// forward declare
namespace cfg
{
	class Server; 
	class Location;
} 
namespace core { class ListenerRuntime;}

enum ConnectionState
{
	READING_HEADERS,
	RESOLVING_SERVER,
	READING_BODY,
	PROCESSING,
	WRITING,
	CONNECTION_CLOSED
};

class Connection
{
	private:
		int clientFd_;
		http_status status_;

		core::ListenerRuntime* listener_;
		const cfg::Server* server_;
		const cfg::Location* location_;

		ConnectionState state_;

		std::string inputBuffer_;
		std::string outputBuffer_;

		size_t contentLength_;
		bool headersComplete_;
		bool keepAlive_;
		bool shouldClose_;

		http::Response response_;
		http::Request request_;

	public:
		Connection(int clientFd, core::ListenerRuntime *listener);
		~Connection();

		void feed(const char *data, size_t len);
		void readingProcess();
		void writingProcess();

		bool doesRequestFinish() const;

		// ========= Getters =========

		std::string &getInputBuffer();
		bool hasOutput() const;
		bool wantsClose() const;
		size_t getMaxBodyClient() const;
		ConnectionState getState() const;

		// ======= Display Function =======
		void displayRequest(std::ostream& os) const;

	private:

		void parseHeader();
		void resolveServer();
		void parseBody();

		// ==== utils of parseBody() ====
		void parseChunkedBody();

		// ==== utils of resolveServer() ====

		bool validateHostHeader();
		cfg::Server* resolveMatchedServer() const;
		bool setResolvedServer(cfg::Server* matchedServer);
		cfg::Server* findServerByHost(const std::string& host) const;
		void resolveLocation();
		bool isLocationPrefixMatch(
			const std::string& requestPath,
			const std::string& locationPath
		) const;

		ssize_t flush();
		void reset();
		void setError(http_status status);
};

class ASocketContext
{
	protected:
		static int epfd_;
		bool isClosed_;
		int fd_;
		core::ListenerRuntime *listener_;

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

	public:
		ClientContext(int fd, core::ListenerRuntime *listener);
		~ClientContext();

		void handleEvent(uint32_t events);
		bool handleRead();
		bool handleWrite();

	private:
		bool handleReadEvent(uint32_t events);
		bool handleWriteEvent(uint32_t events);
		bool shouldCloseFromEvents(uint32_t events) const;
		void processReadyRequest();
};

#endif
