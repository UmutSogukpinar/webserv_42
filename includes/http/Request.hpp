#ifndef REQUEST_HPP
# define REQUEST_HPP

// ===== Standard includes =====
#include <map>

// ===== Custom includes =====
#include "../utils/utils.hpp"

namespace http
{
    static const char CONTENT_LENGTH_HEADER[] = "content-length";
    static const char HOST_HEADER[] = "host";
    static const char TRANSFER_ENCODING_HEADER[] = "transfer-encoding";
    static const char CONNECTION_HEADER[] = "connection";
    static const char COOKIES_HEADER[] = "cookie";

    static const char HTTP_VERSION_1_0[] = "HTTP/1.0";
    static const char HTTP_VERSION_1_1[] = "HTTP/1.1";

    static const char CONNECTION_CLOSE[] = "close";
    static const char CONNECTION_OPEN[] = "keep-alive";

    static const char TRANSFER_ENCODING_CHUNKED[] = "chunked";
}

namespace http
{

	class Request
	{
		private:

			bool keepAlive_;
			bool isChunked_;

			size_t contentLength_;
			std::string target_;
			std::string body_;

			std::string path_;
			std::string method_;
			std::string version_;

			std::map<std::string, std::string> headers_;
			std::map<std::string, std::string> cookies_;


		public:
			Request();
			~Request();

			bool hasBody() const;
			std::string getHeader(const std::string& key) const;
			bool hasHeader(const std::string& key) const;


			bool parseHeaderBlock(
				const std::string& headerBlock, 
				http_status & status
			);

			// ====== Getters & Setters ======

			bool getIsChunked() const;
			int getContentLength() const;
			size_t getBodySize() const;
			const std::string & getBody() const;
			const std::string & getVersion() const;
			const std::string & getPath() const;
			

			void setBody(const std::string & body);

			void appendBody(const std::string & chunk);

			// ======= Display Function =======	
			void display(std::ostream& os) const;
			

		private:
			void reset();

			// ====== utils of processHeaders() ======

			void determineKeepAliveStatus();
			bool extractContentLength(http_status &status);
			bool isHostHeaderValid(http_status &status);
			bool isBodyRequirementsValid(http_status &status);
			bool extractTransferEncoding(http_status &status);

			// ====== utils of parseHeaderBlock() ======

			bool extractAndParseHeaders(
				const std::string& headerBlock,
				std::size_t startPos
			); 

			bool parseHeaderLine(const std::string& headerLine);
			bool processHeaders(http_status &status);
			bool parseRequestLine(
				const std::string &line, 
				http_status &status
			);
			void parseCookies(const std::string& value);

			// ====== utils of parseRequestLine() ======
			
			bool isRequestLineValid(http_status&status) const;

	};
}

#endif
