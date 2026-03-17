#include "../../../includes/config/exceptions/ConfigLocationError.hpp"
#include <sstream>

// * =========== Constructions ===========

ConfigLocationError::ConfigLocationError(
    const std::string& message,
    const SourceLocation& loc
) : message_(message), srcLoc_(loc), isThereSrcLoc_(true)
{}

ConfigLocationError::ConfigLocationError(
    const std::string& message
) : message_(message), srcLoc_(), isThereSrcLoc_(false)
{}

ConfigLocationError::ConfigLocationError(
    const ConfigLocationError& other
) : std::exception(other),
    message_(other.message_),
    srcLoc_(other.srcLoc_),
    isThereSrcLoc_(other.isThereSrcLoc_)
{}

// assignment operator overload
ConfigLocationError&
ConfigLocationError::operator=(const ConfigLocationError& other)
{
    if (this != &other)
    {
        message_ = other.message_;
        srcLoc_ = other.srcLoc_;
    }

    return (*this);
}

// Destructor
ConfigLocationError::~ConfigLocationError() throw() {}

const char* ConfigLocationError::what() const throw()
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
