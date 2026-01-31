#include "server/exceptions/ServerError.hpp"

#include <cerrno>
#include <cstring>

http::ServerError::ServerError(const std::string& where)
	: std::runtime_error(where + ": " + std::strerror(errno)),
	  code_(errno)
{}

http::ServerError::~ServerError() throw() {}

int http::ServerError::code() const
{
	return (code_);
}
