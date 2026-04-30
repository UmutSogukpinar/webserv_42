#include "../../includes/cgi/CGIError.hpp"

CGIError::CGIError(
    ErrorCode code,
    int statusCode,
    const std::string& message
)
    : code_(code),
      statusCode_(statusCode),
      message_(message)
{}

CGIError::~CGIError() throw()
{}

const char* CGIError::what() const throw()
{
    return (message_.c_str());
}

CGIError::ErrorCode CGIError::getCode() const
{
    return (code_);
}

int CGIError::getStatusCode() const
{
    return (statusCode_);
}

const std::string& CGIError::getMessage() const
{
    return (message_);
}
