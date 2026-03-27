#ifndef CORE_SERVER_ERROR_HPP
# define CORE_SERVER_ERROR_HPP

// ======= Standard includes =======
# include <stdexcept>
# include <string>

// ================== App codes ==================

namespace core
{
	enum AppErrorCode
    {
        FATAL_HTTP_SERVER_ERROR = 1001
    };

	class ServerError : public std::runtime_error
	{
	private:
		int sys_errno_; // 0 if none
		int exitCode_;  // 0 if none

		static std::string buildMessage(
			const std::string& where,
			const std::string& detail,
			int sys_errno,
			int exit_code
		);

	public:
		// Syscall (uses current errno)
		explicit ServerError(const std::string& where);

		// Syscall (explicit errno)
		ServerError(const std::string& where, int sys_errno);

		// App error (no errno)
		ServerError(
			const std::string& where,
			const std::string& detail,
			int exit_code
		);

		// App error + explicit errno
		ServerError(
			const std::string& where,
			const std::string& detail,
			int exit_code,
			int sys_errno
		);

		~ServerError() throw();

		int sysErrno() const;
		int exitCode() const;
	};
}

#endif
