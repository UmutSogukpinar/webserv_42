#ifndef CONNECTION_HPP
# define CONNECTION_HPP

// ======= Custom includes =======
# include "../../http/Response.hpp"
# include "../../http/Request.hpp"

#  include "../../CGIHandler.hpp"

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

		CGIHandler cgi_;

	public:
		Connection(int clientFd, core::ListenerRuntime *listener);
		~Connection();

		void feed(const char *data, size_t len);
		void readingProcess();
		void writingProcess();

		bool doesRequestFinish() const;

		void processRequest();


		// ========= Getters =========

		std::string &getInputBuffer();
		bool hasOutput() const;
		bool wantsClose() const;
		size_t getMaxBodyClient() const;
		ConnectionState getState() const;
		const http::Request& getRequest() const;
		const cfg::Location* getMatchedLocation() const;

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

		// ==== utils of isCgiRequest() ====
		bool isCgiRequest() const;

		bool Connection::findCgiScriptEnd(
			const std::string &path,
			std::string::size_type &endPos
		) const;

		// ========= General Utils =========

		ssize_t flush();
		void reset();
		void setError(http_status status);


		// ========== Utils of process() ==========

		void processStaticRequest();
		void processCgi();
		bool isCgiRequest() const;
};

#endif
