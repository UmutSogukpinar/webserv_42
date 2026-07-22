#ifndef CONNECTION_HPP
# define CONNECTION_HPP

# include <sys/types.h>

// ======= Custom includes =======
# include "http/Response.hpp"
# include "http/Request.hpp"
# include "cgi/CGIHandler.hpp"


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
	CGI_RUNNING,
	WRITING,
	CONNECTION_CLOSED
};

class Connection
{
	private:
		typedef void (Connection::*MethodHandler)();
    	typedef std::map<std::string, MethodHandler> MethodHandlerMap;

		enum ChunkParseResult
		{
			CHUNK_INCOMPLETE,
			CHUNK_CONSUMED,
			CHUNK_FINISHED,
			CHUNK_ERROR
		};

		int clientFd_;
		http_status status_;

		core::ListenerRuntime* listener_;
		const cfg::Server* server_;
		const cfg::Location* location_;

		ConnectionState state_;

		std::string inputBuffer_;
		std::string outputBuffer_;
		int responseFileFd_;
		off_t responseFileOffset_;
		off_t responseFileSize_;

		size_t contentLength_;
		bool headersComplete_;
		bool keepAlive_;
		bool shouldClose_;

		http::Response response_;
		http::Request request_;

		CGIHandler cgi_;

	    static MethodHandlerMap staticMethodHandlers_;


	public:
		Connection(int clientFd, core::ListenerRuntime *listener);
		~Connection();

		void feed(const char *data, size_t len);
		void readingProcess();
		void writingProcess();

		bool doesRequestFinish() const;

		void processRequest();
		bool isCgiRunning() const;
		int getCgiInputFd() const;
		int getCgiOutputFd() const;
		bool handleCgiInput();
		bool handleCgiOutput();
		bool hasImmediateCgiWork() const;
		bool finalizeCgiIfReady();
		bool checkCgiTimeout();
		void closeCgiInput();
		void closeCgiOutput();
		void failCgi(http_status status);


		// ========= Getters =========

		std::string &getInputBuffer();
		bool hasOutput() const;
		bool hasBufferedInput() const;
		bool hasPendingWriteData() const;
		bool hasPendingFileData() const;
		ssize_t sendFileData(size_t maxBytes);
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

		// ============ Parse & Resolving ============

		void parseHeader();
		void resolveServer();
		void parseBody();

		// ==== utils of parseBody() ====
		void parseChunkedBody();
		ChunkParseResult parseNextChunk();
		bool parseChunkSize(const std::string& chunkLine, size_t& chunkSize);
		bool validateChunkBodyLimit(size_t chunkSize);
		ChunkParseResult consumeFinalChunk(size_t chunkDataStart);
		ChunkParseResult consumeChunkData(
			size_t chunkDataStart,
			size_t chunkSize
		);

		// ==== utils of resolveServer() ====

		const cfg::Server* resolveMatchedServer() const;
		bool setResolvedServer(const cfg::Server* matchedServer);
		const cfg::Server* findServerByHost(const std::string& host) const;
		void resolveLocation();
		bool isLocationPrefixMatch(
			const std::string& requestPath,
			const std::string& locationPath
		) const;

		// ==== utils of isCgiRequest() ====

		bool findCgiScriptEnd(const std::string &path) const;
		bool findExecutableCgi(const std::string &path) const;

		// ========= General Utils =========

		void reset();
		void closeResponseFile();
		void setError(http_status status);
		void beginResponse(http_status status);
		void buildErrorResponse(http_status status);
		void finalizeResponse();
		bool isMethodAllowed(const std::string& method) const;
		void buildMethodNotAllowedResponse();
		void handleRedirect();
		bool isPathTraversal(const std::string& path) const;
		std::string buildFilesystemPath(const std::string& requestPath) const;
		bool resolveIndexFile(const std::string& dirPath, std::string& outPath) const;
		bool loadFile(const std::string& path, std::string& out, size_t& size) const;
		std::string guessContentType(const std::string& path) const;

		// ========== Utils of process() ==========

		void processStaticRequest();
		void processCgi();
		bool isCgiRequest() const;
		void buildCgiResponseFromOutput(const std::string& output);

		// ========== Method Functions ==========

		static MethodHandlerMap createStaticMethodHandlers();
		bool dispatchStaticMethod(const std::string& method);

		void handleGet();
		void handleHead();
		void handleGetHead(bool isHead);
		void handleOptions();
		void handlePost();
		void handleDelete();
		void handlePut();

		// ============== AutoIndex ==============

		std::string buildAutoIndex(
			const std::string& dirPath,
			const std::string& uriPath
		) const;

		void buildAutoIndexResponse(
			const std::string& fullPath,
			const std::string& requestPath,
			bool isHead
		);

		// ============= Utils of handleGetHead() =============

		void handleDirectoryGetHead(
			const std::string& requestPath,
			const std::string& fullPath,
			bool isHead
		);

		void handleFileGetHead(const std::string& fullPath, bool isHead);
		void buildFileResponse(const std::string& fullPath, bool isHead);
		bool tryServeIndexFile(const std::string& fullPath, bool isHead);
		bool shouldRedirectDirectory(const std::string& requestPath) const;
		void buildDirectoryRedirectResponse(const std::string& requestPath);

};

#endif
