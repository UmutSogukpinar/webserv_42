#include <sstream>
#include <cstring>

#include "../../includes/utils/utils.hpp"
#include "../../includes/server/context/Connection.hpp"
#include "../../includes/server/context/ASocketContext.hpp"

struct CgiOutputParts
{
    std::string headerBlock;
    std::string body;
};

static bool isFullHttpResponse(const std::string& output)
{
    static const char FULL_HTTP_RESPONSE_PREFIX[] = "HTTP/";
    static const std::string::size_type STRING_BEGIN = 0;

    return (output.find(FULL_HTTP_RESPONSE_PREFIX) == STRING_BEGIN);
}

static CgiOutputParts splitCgiOutput(const std::string& output)
{
    static const std::string CGI_LF_HEADER_END = "\n\n";
    static const std::string::size_type STRING_BEGIN = 0;

    CgiOutputParts parts;

    const std::string::size_type crlfHeaderEnd =
        output.find(http::HEADER_END);
    if (crlfHeaderEnd != std::string::npos)
    {
        parts.headerBlock = output.substr(STRING_BEGIN, crlfHeaderEnd);
        parts.body =
            output.substr(crlfHeaderEnd + std::strlen(http::HEADER_END));
        return (parts);
    }

    const std::string::size_type lfHeaderEnd =
        output.find(CGI_LF_HEADER_END);
    if (lfHeaderEnd != std::string::npos)
    {
        parts.headerBlock = output.substr(STRING_BEGIN, lfHeaderEnd);
        parts.body = output.substr(lfHeaderEnd + CGI_LF_HEADER_END.length());
        return (parts);
    }

    parts.body = output;
    return (parts);
}

static std::string stripTrailingCarriageReturn(const std::string& line)
{
    static const char CARRIAGE_RETURN = '\r';
    static const std::string::size_type STRING_BEGIN = 0;
    static const std::string::size_type PREVIOUS_CHAR_OFFSET = 1;

    if (!line.empty()
        && line[line.length() - PREVIOUS_CHAR_OFFSET] == CARRIAGE_RETURN)
        return (line.substr(STRING_BEGIN,
            line.length() - PREVIOUS_CHAR_OFFSET));
    return (line);
}

static bool splitCgiHeaderLine(
    const std::string& rawLine,
    std::string& key,
    std::string& value
)
{
    static const char HEADER_SEPARATOR = ':';
    static const std::string::size_type STRING_BEGIN = 0;
    static const std::string::size_type NEXT_CHAR_OFFSET = 1;

    const std::string line = stripTrailingCarriageReturn(rawLine);
    if (line.empty()) return (false);

    const std::string::size_type colonPos = line.find(HEADER_SEPARATOR);
    if (colonPos == std::string::npos) return (false);

    key = trim(line.substr(STRING_BEGIN, colonPos));
    value = trim(line.substr(colonPos + NEXT_CHAR_OFFSET));
    return (true);
}

static void applyCgiHeaderLine(
    http::Response& response,
    const std::string& line
)
{
    static const char CGI_STATUS_HEADER[] = "status";
    static const char SET_COOKIE_HEADER[] = "set-cookie";
    static const int DEFAULT_CGI_STATUS = HTTP_OK;

    std::string key;
    std::string value;

    if (!splitCgiHeaderLine(line, key, value)) return ;

    const std::string lowerKey = toLower(key);
    if (lowerKey == CGI_STATUS_HEADER)
    {
        std::istringstream statusStream(value);
        int code = DEFAULT_CGI_STATUS;

        statusStream >> code;
        response.setStatus(code);
        return ;
    }

    if (lowerKey == SET_COOKIE_HEADER)
        response.addSetCookie(value);
    else
        response.setHeader(key, value);
}

static void applyCgiHeaders(
    http::Response& response,
    const std::string& headerBlock
)
{
    std::istringstream headerStream(headerBlock);
    std::string line;

    while (std::getline(headerStream, line))
        applyCgiHeaderLine(response, line);
}

static void applyCgiBody(
    http::Response& response,
    const http::Request& request,
    const std::string& body
)
{
    static const char CONTENT_LENGTH_HEADER[] = "Content-Length";

    if (request.getMethod() == METHOD_HEAD)
        response.setHeader(CONTENT_LENGTH_HEADER, toStr(body.size()));
    else
        response.setBody(body);
}

void Connection::buildCgiResponseFromOutput(const std::string& output)
{
    static const int DEFAULT_CGI_STATUS = HTTP_OK;

    if (output.empty())
    {
        setError(HTTP_BAD_GATEWAY);
        return ;
    }

    if (isFullHttpResponse(output))
    {
        outputBuffer_ = output;
        state_ = WRITING;
        return ;
    }

    beginResponse(DEFAULT_CGI_STATUS);

    const CgiOutputParts parts = splitCgiOutput(output);
    applyCgiHeaders(response_, parts.headerBlock);
    applyCgiBody(response_, request_, parts.body);
    finalizeResponse();
}
