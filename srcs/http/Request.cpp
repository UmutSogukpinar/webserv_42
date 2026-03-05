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
    }
}

// Forward declare static helper functions
static bool isVersionValid(const std::string &version);
static bool isMethodValid(const std::string &method);
static bool isTargetValid(const std::string &target);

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
    if (method_.empty() || target_.empty() || version_.empty()) return (false);
    if (doesRequestLineDirectivesHaveSpaces()) return (false);
    if (!isVersionValid(version_)) return (false);

    return (true);
}

bool http::Request::doesRequestLineDirectivesHaveSpaces() const
{
    return (method_.find(' ') != std::string::npos || 
            target_.find(' ') != std::string::npos || 
            version_.find(' ') != std::string::npos);
}

static bool isVersionValid(const std::string &version)
{
    const std::vector<std::string> validVersions =
        std::vector<std::string>(1, "HTTP/1.0");

    std::vector<std::string>::const_iterator it = validVersions.begin();
    std::vector<std::string>::const_iterator end = validVersions.end();

    for (; it != end; ++it)
    {
        if (version == *it) return (true);
    }
    return (false);
}

static bool isMethodValid(const std::string &method)
{
    static const std::vector<std::string> validMethods =
    {
        "GET",
        "POST",
        "HEAD",
        "PUT",
        "DELETE"
    };

    std::vector<std::string>::const_iterator it = validMethods.begin();
    std::vector<std::string>::const_iterator end = validMethods.end();

    for (; it != end; ++it)
    {
        if (method == *it) return (true);
    }
    return (false);
}

static bool isTargetValid(const std::string &target)
{
    // TODO: Implement more comprehensive target validation
    return (!target.empty());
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
