#ifndef REQUEST_HPP
# define REQUEST_HPP

// ===== Built-in includes =====
#include <map>

// ===== Custom includes =====
#include "../utils/utils.hpp"

namespace http
{
    static const char CONTENT_LENGTH_HEADER[] = "content-length";
    static const char CONTENT_TYPE_HEADER[] = "content-type";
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

			std::string rawHeader_;
			std::string body_;


			std::string rawUri_;
			std::string path_;
			std::string queryString_;

			std::string method_;
			std::string version_;

			std::map<std::string, std::string> headers_;
			
			std::map<std::string, std::string> cookies_;
			std::string rawCookies_;


		public:
			Request();
			~Request();

			void reset();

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
			const std::string & getMethod() const;
			const std::string & getQueryString() const;
			bool getKeepAlive() const;
			const std::string & getRawCookies() const;
			std::string getCookie(const std::string& name) const;
			bool hasCookie(const std::string& name) const;
			const std::map<std::string, std::string> & getCookies() const;
			const std::map<std::string, std::string> & getHeaders() const;

			void setBody(const std::string & body);

			void appendBody(const std::string & chunk);

			// ======= Display Function =======	
			void display(std::ostream& os) const;
			

		private:

			// ====== utils of parseHeaderBlock() ======

			bool parseHeaderDirectives(
				const std::string& headerBlock,
				std::size_t startPos
			); 

			bool parseHeaderDirective(const std::string& headerLine);
			bool processHeaders(http_status &status);
			bool parseRequestLine(
				const std::string &line, 
				http_status &status
			);
			void processCookies(const std::string& value);

			// ====== utils of processHeaders() ======

			void determineKeepAliveStatus();
			bool extractContentLength(http_status &status);
			bool isHostHeaderValid(http_status &status);
			bool isBodyRequirementsValid(http_status &status);
			bool extractTransferEncoding(http_status &status);

			// ====== utils of parseRequestLine() ======
			
			bool isRequestLineValid(http_status&status) const;
			void parseRawUri();

	};
}

#endif
