#include <vector>

#include "Request.hpp"
#include "utils.hpp"

// ============= Ctor & Dtor =============

http::Request::Request()
    : contentLength_(0)
{
}

http::Request::~Request() {}

// ============= Methods =============

bool http::Request::parseHeaderBlock(const std::string &headerBlock, int &errorStatus)
{
    errorStatus = HTTP_BAD_REQUEST;
    reset();

    const std::string lineEnder = "\r\n";
    std::size_t lineEnd = headerBlock.find(lineEnder);
    if (lineEnd == std::string::npos) return (false);

    const std::string requestLine = headerBlock.substr(0, lineEnd);
    if (!parseRequestLine(requestLine)) return (false);

    std::size_t pos = lineEnd + lineEnder.size();

    while (pos < headerBlock.size())
    {
        std::size_t end = headerBlock.find(lineEnder, pos);

        if (end == std::string::npos || end <= pos) break;

        const std::string headerLine = headerBlock.substr(pos, end - pos);
        pos = end + lineEnder.size();

        std::size_t colonPos = headerLine.find(':');
        if (colonPos == std::string::npos) return (false);

        std::string headerName = headerLine.substr(0, colonPos);
        std::string headerValue = headerLine.substr(colonPos + 1);

        std::string trimmedHeaderName = trim(headerName);
        std::string value = trim(headerValue);
        std::string key = toLower(trimmedHeaderName);

        headers_[key] = value;

        errorStatus = HTTP_OK;
    }
    return (true);
}

// Forward declare static helper functions
static bool isVersionValid(const std::string &version);
static bool isMethodValid(const std::string &method);

bool http::Request::parseRequestLine(const std::string &line)
{
    char spaceChar = ' ';

    std::size_t methodIndex = line.find(spaceChar);
    if (methodIndex == std::string::npos) return (false);

    std::size_t targetIndex = line.find(spaceChar, methodIndex + 1);
    if (targetIndex == std::string::npos) return (false);

    std::size_t versionIndex = line.find(spaceChar, targetIndex + 1);
    if (versionIndex == std::string::npos) return (false);

    method_ = line.substr(0, methodIndex);
    target_ = line.substr(methodIndex + 1, targetIndex - (methodIndex + 1));
    version_ = line.substr(targetIndex + 1, versionIndex - (targetIndex + 1));

    // Validate request line directives
    if (!isMethodValid(method_) || !isVersionValid(version_)) return (false);

    return (true);
}

/**
 * @brief Checks whether the request line directives contain spaces.
 *
 * @return true if any directive contains a space, false otherwise.
 */
bool http::Request::doesRequestLineDirectivesHaveSpaces() const
{
    return (method_.find(' ') != std::string::npos || 
            target_.find(' ') != std::string::npos || 
            version_.find(' ') != std::string::npos);
}

/**
 * @brief Validates the HTTP version string.
 *
 * @param version The HTTP version string to validate.
 * 
 * @return true if the version is supported, false otherwise.
 */
static bool isVersionValid(const std::string &version)
{
    return (version == "HTTP/1.1" || version == "HTTP/1.0");
}

/**
 * @brief Validates the HTTP request method.
 *
 * Checks whether the provided method is one of the supported
 * HTTP methods.
 *
 * Supported methods:
 * - GET
 * - POST
 * - DELETE
 * - PUT
 * - HEAD
 *
 * @param method The HTTP method to validate.
 * 
 * @return true if the method is supported, false otherwise.
 */
static bool isMethodValid(const std::string &method)
{
    if (method == "GET" || method == "POST" || method == "DELETE" || 
        method == "PUT" || method == "HEAD")
        return (true);

    return false;
}

void http::Request::reset()
{
    method_.clear();
    version_.clear();
    headers_.clear();
    body_.clear();
    path_.clear();
    contentLength_ = 0;
}
