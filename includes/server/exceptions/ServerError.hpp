#ifndef HTTP_SERVER_ERROR_HPP
# define HTTP_SERVER_ERROR_HPP

# include <stdexcept>
# include <string>

namespace http
{
	class ServerError : public std::runtime_error
	{
		public:
			ServerError(const std::string& where);
			~ServerError() throw();

			int code() const;

		private:
			int code_;
	};
}

#endif
