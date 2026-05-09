#ifndef CONNECTION_HPP
# define CONNECTION_HPP

// ======= Custom includes =======
# include "../../http/Response.hpp"
# include "../../http/Request.hpp"

#  include "../../cgi/CGIHandler.hpp"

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
		bool hasPendingWriteData() const;
		bool wantsClose() const;
		const char *getWriteBufferData() const;
		size_t getWriteBufferSize() const;
		void consumeWrittenBytes(size_t bytes);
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

		cfg::Server* resolveMatchedServer() const;
		bool setResolvedServer(cfg::Server* matchedServer);
		cfg::Server* findServerByHost(const std::string& host) const;
		void resolveLocation();
		bool isLocationPrefixMatch(
			const std::string& requestPath,
			const std::string& locationPath
		) const;

		// ==== utils of isCgiRequest() ====

		bool findCgiScriptEnd(const std::string &path) const;

		// ========= General Utils =========

		void reset();
		void setError(http_status status);
		void buildErrorResponse(http_status status);
		void finalizeResponse();
		bool isMethodAllowed(const std::string& method) const;
		void buildMethodNotAllowedResponse();
		void handleRedirect();
		void handleGetHead(bool isHead);
		void handleOptions();
		void handlePost();
		void handleDelete();
		bool isPathTraversal(const std::string& path) const;
		std::string buildFilesystemPath(const std::string& requestPath) const;
		bool resolveIndexFile(const std::string& dirPath, std::string& outPath) const;
		bool loadFile(const std::string& path, std::string& out, size_t& size) const;
		std::string buildAutoIndex(const std::string& dirPath, const std::string& uriPath) const;
		std::string guessContentType(const std::string& path) const;


		// ========== Utils of process() ==========

		void processStaticRequest();
		void processCgi();
		bool isCgiRequest() const;
};

#endif
