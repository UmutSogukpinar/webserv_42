#include "server/exceptions/ServerError.hpp"

#include <cerrno>
#include <cstring>
#include <cstdio>

std::string core::ServerError::buildMessage(
	const std::string& where,
	const std::string& detail,
	int sys_errno,
	int app_code
)
{
	std::string msg;

	msg.reserve(128);
	msg += where;

	if (!detail.empty())
	{
		msg += ": ";
		msg += detail;
	}

	if (sys_errno != 0)
	{
		msg += " (";
		msg += std::strerror(sys_errno);
		msg += ")";
	}

	if (app_code != 0)
	{
		msg += " [code=";
		char buf[16];
		std::snprintf(buf, sizeof(buf), "%d", app_code);
		msg += buf;
		msg += "]";
	}

	return (msg);
}

core::ServerError::ServerError(const std::string& where)
	: std::runtime_error(buildMessage(where, "", errno, 0)),
	  sys_errno_(errno),
	  exitCode_(0)
{}

core::ServerError::ServerError(const std::string& where, int sys_errno)
	: std::runtime_error(buildMessage(where, "", sys_errno, 0)),
	  sys_errno_(sys_errno),
	  exitCode_(0)
{}

core::ServerError::ServerError(
	const std::string& where,
	const std::string& detail,
	int app_code
)
	: std::runtime_error(buildMessage(where, detail, 0, app_code)),
	  sys_errno_(0),
	  exitCode_(app_code)
{}

core::ServerError::ServerError(
	const std::string& where,
	const std::string& detail,
	int app_code,
	int sys_errno
)
	: std::runtime_error(buildMessage(where, detail, sys_errno, app_code)),
	  sys_errno_(sys_errno),
	  exitCode_(app_code)
{}

core::ServerError::~ServerError() throw() {}

int core::ServerError::sysErrno() const
{
	return (sys_errno_);
}

int core::ServerError::exitCode() const
{
	return (exitCode_);
}
