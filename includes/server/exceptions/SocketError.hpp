#ifndef SOCKET_ERROR_HPP
# define SOCKET_ERROR_HPP

# include <stdexcept>
# include <string>

class SocketError : public std::runtime_error
{
	public:
		SocketError(const std::string& where);
		~SocketError() throw();

		int code() const;

	private:
		int code_;
};

#endif
