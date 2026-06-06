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

/**
 * @brief Checks whether CGI output is already a complete HTTP response.
 *
 * @param output Raw output produced by the CGI process.
 *
 * @return true if the output starts with an HTTP status line prefix.
 */
static bool isFullHttpResponse(const std::string& output)
{
    static const char FULL_HTTP_RESPONSE_PREFIX[] = "HTTP/";
    static const std::string::size_type STRING_BEGIN = 0;

    return (output.find(FULL_HTTP_RESPONSE_PREFIX) == STRING_BEGIN);
}

/**
 * @brief Splits CGI output into optional header block and body.
 *
 * Supports both CRLF and LF-only CGI header separators. If no separator is
 * present, the full output is treated as body content.
 *
 * @param output Raw output produced by the CGI process.
 *
 * @return CgiOutputParts containing parsed headers and body.
 */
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

/**
 * @brief Removes a trailing carriage return from a header line.
 *
 * @param line Header line read from the CGI output stream.
 *
 * @return The line without a final carriage return character.
 */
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

/**
 * @brief Parses a single CGI header line into key and value fields.
 *
 * @param rawLine Header line before normalization.
 * @param key Destination for the trimmed header key.
 * @param value Destination for the trimmed header value.
 *
 * @return true if the line contains a valid header separator.
 */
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

/**
 * @brief Applies one CGI header line to the HTTP response.
 *
 * Handles CGI Status and Set-Cookie headers specially; all other valid headers
 * are forwarded as ordinary response headers.
 *
 * @param response Response object being built.
 * @param line Raw CGI header line.
 */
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

/**
 * @brief Applies all parsed CGI header lines to the response.
 *
 * @param response Response object being built.
 * @param headerBlock Raw CGI header block without the body separator.
 */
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

/**
 * @brief Applies CGI body content to the response.
 *
 * HEAD requests preserve the body length in the Content-Length header without
 * writing the body itself.
 *
 * @param response Response object being built.
 * @param request Request associated with the CGI response.
 * @param body Parsed CGI body content.
 */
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

/**
 * @brief Builds the outbound HTTP response from CGI process output.
 *
 * Accepts complete HTTP responses as-is. Otherwise, parses CGI-style headers,
 * applies them to the current response, appends the body, and finalizes the
 * connection output buffer.
 *
 * @param output Raw output produced by the CGI process.
 */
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
