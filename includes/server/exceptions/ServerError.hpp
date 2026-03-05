#ifndef CORE_SERVER_ERROR_HPP
# define CORE_SERVER_ERROR_HPP

# include <stdexcept>
# include <string>

// ================== App codes ==================

# define FATAL_HTTP_SERVER_ERROR 1001

namespace core
{
	class ServerError : public std::runtime_error
	{
	private:
		int sys_errno_; // 0 if none
		int app_code_;  // 0 if none

		static std::string buildMessage(
			const std::string& where,
			const std::string& detail,
			int sys_errno,
			int app_code
		);

	public:
		// Syscall (uses current errno)
		explicit ServerError(const std::string& where);

		// Syscall (explicit errno)
		ServerError(const std::string& where, int sys_errno);

		// App error (no errno)
		ServerError(const std::string& where, const std::string& detail, int app_code);

		// App error + explicit errno (rare, but sometimes useful)
		ServerError(const std::string& where, const std::string& detail, int app_code, int sys_errno);

		~ServerError() throw();

		int sysErrno() const;
		int appCode() const;
	};
}

#endif
