#include "SocketError.hpp"

#include <cerrno>
#include <cstring>

SocketError::SocketError(const std::string& where)
	: std::runtime_error(where + ": " + std::strerror(errno)),
	  code_(errno)
{}

SocketError::~SocketError() throw() {}

int SocketError::code() const
{
	return (code_);
}
