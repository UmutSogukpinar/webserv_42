#include "../../../includes/config/exceptions/ConfigServerError.hpp"
#include "../../../includes/config/SourceLocation.hpp"
#include <sstream>

// * =========== Constructions ===========

configServerError::configServerError(
    const std::string& message,
    const SourceLocation& loc
) : message_(message), srcLoc_(loc), isThereSrcLoc_(true)
{}

configServerError::configServerError(
    const std::string& message
) : message_(message), srcLoc_(), isThereSrcLoc_(false)
{}

configServerError::configServerError(
    const configServerError& other
) : std::exception(other),
    message_(other.message_),
    srcLoc_(other.srcLoc_),
    isThereSrcLoc_(other.isThereSrcLoc_)
{}

// assignment operator overload
configServerError&
configServerError::operator=(const configServerError& other)
{
    if (this != &other)
    {
        message_ = other.message_;
        srcLoc_ = other.srcLoc_;
    }

    return (*this);
}

// Destructor
configServerError::~configServerError() throw() {}

const char* configServerError::what() const throw()
{
    std::ostringstream oss;
    if (isThereSrcLoc_)
    {
        oss << srcLoc_.getFile()
            << ":" << srcLoc_.getLine()
            << ":" << srcLoc_.getColumn()
            << ": " << message_;
    }
    else
        oss << message_;
    
    full_ = oss.str();

    return (full_.c_str());
}
