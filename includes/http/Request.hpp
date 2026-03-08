#ifndef REQUEST_HPP
# define REQUEST_HPP

#include <cstddef>
#include <map>
#include <string>

# ifndef CONTENT_LENGTH_HEADER
#  define CONTENT_LENGTH_HEADER "content-length:"
# endif

# ifndef HOST_HEADER
#  define HOST_HEADER "host"
# endif

# ifndef TRANSFER_ENCODING_HEADER
#  define TRANSFER_ENCODING_HEADER "transfer-encoding:"
#endif

# ifndef CONNECTION_HEADER
#  define CONNECTION_HEADER "connection"
# endif

# ifndef COOKIES_HEADER
#  define COOKIES_HEADER "cookie"
# endif

# ifndef HTTP_VERSION_1_0
#  define HTTP_VERSION_1_0 "HTTP/1.0"
#endif

# ifndef HTTP_VERSION_1_1
#  define HTTP_VERSION_1_1 "HTTP/1.1"
#endif

# ifndef CONNECTION_CLOSE
#  define CONNECTION_CLOSE "close"
# endif

# ifndef CONNECTION_OPEN
#  define CONNECTION_OPEN "keep-alive"
# endif

namespace http
{
	class Request
	{
		private:

			bool keepAlive_;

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

			bool parseHeaderBlock(
				const std::string& headerBlock, 
				int & status
			);

			// Getters & Setters
			int getContentLength() const;

		private:
			void reset();

			// ====== utils of processHeaders() ======

			bool validateHostHeader(int &status);
			bool extractContentLength(int &status);
			bool validateBodyRequirements(int &status);
			void determineKeepAliveStatus();

			// ====== utils of parseHeaderBlock() ======

			bool extractAndParseHeaders(
				const std::string& headerBlock,
				std::size_t startPos
			); 

			bool parseHeaderLine(const std::string& headerLine);
			bool processHeaders(int &status);
			bool parseRequestLine(
				const std::string &line, 
				int &status
			);
			void parseCookies(const std::string& value);

			// ====== utils of parseRequestLine() ======
			
			bool isRequestLineValid(int &status) const;

	};
}

#endif
