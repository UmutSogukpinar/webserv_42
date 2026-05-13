#ifndef CGI_ERROR_HPP
#define CGI_ERROR_HPP

#include <exception>
#include <string>

class CGIError : public std::exception
{
public:
    enum ErrorCode
    {
        INVALID_REQUEST,
        INVALID_LOCATION,
        SCRIPT_NOT_FOUND,
        SCRIPT_NOT_EXECUTABLE,
        SCRIPT_IS_DIRECTORY,
        SCRIPT_IS_NON_REGULAR,
        PIPE_FAILED,
        FORK_FAILED,
        DUP2_FAILED,
        CHDIR_FAILED,
        EXECVE_FAILED,
        TIMEOUT,
        INVALID_CGI_OUTPUT,
        INTERNAL_ERROR,
        SCRIPT_FAILED
    };

    CGIError(
        ErrorCode code,
        int statusCode,
        const std::string& message
    );

    virtual ~CGIError() throw();

    virtual const char* what() const throw();

    ErrorCode getCode() const;
    int getStatusCode() const;
    const std::string& getMessage() const;

private:
    ErrorCode code_;
    int statusCode_;
    std::string message_;
};

#endif