#ifndef REQUEST_HPP
# define REQUEST_HPP

#include <cstddef>
#include <map>
#include <string>

# ifndef CONTENT_LENGTH_HEADER
#  define CONTENT_LENGTH_HEADER "Content-Length:"
# endif

namespace http
{
	class Request
	{
		private:

			size_t contentLength_;
			std::string target_;
			std::string body_;

			std::string path_;
			std::string method_;
			std::string version_;

			std::map<std::string, std::string> headers_;

		public:
			Request();
			~Request();

			bool parseHeaderBlock(const std::string& headerBlock, int & errorStatus);

		private:
			void reset();
			bool parseRequestLine(const std::string &line);
			bool doesRequestLineDirectivesHaveSpaces() const;
		
	};
}


#endif
