// ===== Built-in includes =====
#include <vector>
#include <limits>

// ===== Custom includes =====
#include "../../includes/http/Request.hpp"
#include "../../includes/utils/utils.hpp"

static bool parseContentLengthValue(
    const std::string& value,
    size_t& parsedLength
)
{
    if (value.empty()) return (false);

    parsedLength = 0;
    const size_t maxValue = std::numeric_limits<size_t>::max();

    for (std::string::size_type i = 0; i < value.length(); ++i)
    {
        const unsigned char c = static_cast<unsigned char>(value[i]);
        if (!std::isdigit(c)) return (false);

        const size_t digit = c - '0';
        if (parsedLength > (maxValue - digit) / 10) return (false);
        parsedLength = parsedLength * 10 + digit;
    }

    return (true);
}

// ========================== Ctor & Dtor ==========================

http::Request::Request()
    :   keepAlive_(true),
        isChunked_(false),
        contentLength_(0)
{}

http::Request::~Request() {}

// ========================== Methods ==========================

/**
 * @brief Reset the HTTP request to its initial empty state.
 */
void http::Request::reset()
{
    keepAlive_ = true;
    isChunked_ = false;
    contentLength_ = 0;

    rawUri_.clear();
    rawHeader_.clear();
    body_.clear();

    method_.clear();
    version_.clear();

    rawUri_.clear();
    path_.clear();
    queryString_.clear();

    cookies_.clear();
    rawCookies_.clear();
    headers_.clear();
}

/**
 * @brief Checks whether the HTTP request contains a message body.
 *
 * A request is considered to have a body when:
 * - Transfer-Encoding is set to chunked.
 * - Content-Length exists and its numeric value is greater than zero.
 *
 * If neither condition is met, the request is treated as bodyless.
 *
 * @return true if the request has a body, false otherwise.
 */
bool http::Request::hasBody() const
{
    const std::string transferEncoding = getHeader(TRANSFER_ENCODING_HEADER);

    if (transferEncoding == TRANSFER_ENCODING_CHUNKED) return (true);
    return (contentLength_ > 0);
}

/**
 * @brief Checks whether a header exists in the request.
 *
 * The lookup is case-insensitive because HTTP header field names are
 * case-insensitive. The given key is normalized to lowercase before
 * searching in the internal header map.
 *
 * @param key Header name to search for.
 *
 * @return true if the header exists, false otherwise.
 */
bool http::Request::hasHeader(const std::string& key) const
{
    return (headers_.find(toLower(key)) != headers_.end());
}

/**
 * @brief Parses the full HTTP header block of a request.
 *
 * @param headerBlock The raw HTTP header block to parse.
 * @param status Reference to the HTTP status code updated during parsing.
 *
 * @return true if the request line, headers, and header validation are
 * successfully parsed and processed.
 * @return false if the request line is malformed, headers are invalid,
 * or header processing fails.
 */
bool http::Request:: parseHeaderBlock(const std::string &headerBlock, http_status &status)
{
    reset();

    rawHeader_ = headerBlock;
    const std::string LINE_ENDER = "\r\n";

    std::size_t lineEnd = headerBlock.find(LINE_ENDER);
    if (lineEnd == std::string::npos)
    {
        status = HTTP_BAD_REQUEST;
        return (false);
    }

    const std::string requestLine = headerBlock.substr(0, lineEnd);
    if (!parseRequestLine(requestLine, status)) return (false);
    std::size_t headersStartPos = lineEnd + LINE_ENDER.size();
    if (!parseHeaderDirectives(headerBlock, headersStartPos)) return (false);

    return (processHeaders(status));
}

// ================== Utils of parseHeaderBlock() ==================

/**
 * @brief Parses the HTTP request line.
 *
 * After extraction, the method and version are validated.
 *
 * @param line The raw HTTP request line.
 * 
 * @return true if parsing and validation succeed, false otherwise.
 */
bool http::Request::parseRequestLine(const std::string &line, http_status &status)
{
    static const char SPACE_CHAR = ' ';
    int NEXT_CHAR = 1;

    std::size_t methodIndex = line.find(SPACE_CHAR);
    if (methodIndex == std::string::npos)
	{
		status = HTTP_BAD_REQUEST;
		return (false);
	}

    std::size_t targetIndex = line.find(SPACE_CHAR, methodIndex + NEXT_CHAR);
    if (targetIndex == std::string::npos)
	{
		status = HTTP_BAD_REQUEST;
		return (false);
	}

    method_ = line.substr(0, methodIndex);
    rawUri_ = line.substr(
        methodIndex + NEXT_CHAR, 
        targetIndex - (methodIndex + NEXT_CHAR)
    );
    version_ = line.substr(targetIndex + NEXT_CHAR);

    parseRawUri();

    if (!isRequestLineValid(status)) return (false);

    return (true);
}

/**
 * @brief Parses HTTP header lines from a header block.
 *
 * @param headerBlock The full header section of the HTTP request.
 * @param startPos The starting index within headerBlock where headers begin.
 *
 * @return true if all header lines are successfully parsed.
 * @return false if any header line is malformed or parsing fails.
 */
bool http::Request::parseHeaderDirectives(
    const std::string& headerBlock, 
    std::size_t startPos
) 
{
    const std::string LINE_ENDER = "\r\n";
    std::size_t pos = startPos;

    while (pos < headerBlock.size()) 
    {
        std::size_t end = headerBlock.find(LINE_ENDER, pos);

        if (end == std::string::npos || end <= pos) break;

        const std::string headerLine = headerBlock.substr(pos, end - pos);
        pos = end + LINE_ENDER.size();

        if (!parseHeaderDirective(headerLine)) return (false);
    }
    
    return (true);
}

/**
 * @brief Parses a single HTTP header line and stores it in the header map.
 *
 * Special handling is applied for the "cookie" header which is delegated
 * to processCookies().
 *
 * Example header line:
 *      "Content-Type: text/html"
 *
 * @param headerLine A single HTTP header line.
 *
 * @return true if the header line is valid and successfully parsed.
 * @return false if the header line does not contain a valid ':' separator.
 */
bool http::Request::parseHeaderDirective(const std::string& headerLine)
{
    const char HEADER_SEPARATOR = ':';
    const std::size_t NEXT_CHAR = 1;

    std::size_t colonPos = headerLine.find(HEADER_SEPARATOR);
    if (colonPos == std::string::npos) return (false);

    std::string headerName = headerLine.substr(0, colonPos);
    std::string headerValue = headerLine.substr(colonPos + NEXT_CHAR);

    std::string key = toLower(trim(headerName));
    std::string value = trim(headerValue);

    if (key.empty()) return (false);

    const bool isFramingHeader =
        key == HOST_HEADER ||
        key == CONTENT_LENGTH_HEADER ||
        key == TRANSFER_ENCODING_HEADER;

    if (isFramingHeader && headers_.find(key) != headers_.end())
        return (false);

    if (key == COOKIES_HEADER) processCookies(value);
    else headers_[key] = value;

    return (true);
}

/**
 * @brief Processes and validates HTTP request headers.
 *
 * Performs the main header validation steps including:
 * - Host header validation
 * - Content-Length extraction
 * - Body requirement checks for specific HTTP methods
 * - Determining keep-alive status
 *
 * If any validation fails, the appropriate HTTP error status is set.
 *
 * @param status Reference to store the HTTP error code if validation fails.
 * 
 * @return true if headers are valid, false otherwise.
 */
bool http::Request::processHeaders(http_status &status)
{
    if (!isHostHeaderValid(status)) return (false);
    
    if (!extractContentLength(status)) return (false);
    if (!extractTransferEncoding(status)) return (false);
    
    if (!isBodyRequirementsValid(status)) return (false);

    determineKeepAliveStatus();
    status = HTTP_OK;
    return (true);
}

/**
 * @brief Stores and parses the Cookie header value.
 *
 * If multiple Cookie headers are received, their values are merged
 * into a single raw cookie string separated by "; ".
 *
 * @param value The Cookie header value.
 */
void http::Request::processCookies(const std::string &value)
{
    const char COOKIE_SEPARATOR = ';';
    const char COOKIE_ASSIGN = '=';
    const std::string::size_type NEXT_CHAR = 1;

    std::string::size_type start = 0;
    std::string::size_type end = 0;

    if (!value.empty())
    {
        if (!rawCookies_.empty())
            rawCookies_ += "; ";
        rawCookies_ += value;
    }

    while (start < value.length())
    {
        end = value.find(COOKIE_SEPARATOR, start);
        if (end == std::string::npos)
            end = value.length();

        std::string pair = value.substr(start, end - start);
        std::string::size_type eqPos = pair.find(COOKIE_ASSIGN);

        if (eqPos != std::string::npos)
        {
            std::string cookieName = trim(pair.substr(0, eqPos));
            std::string cookieValue = trim(pair.substr(eqPos + NEXT_CHAR));

            if (!cookieName.empty())
                cookies_[cookieName] = cookieValue;
        }

        start = end + NEXT_CHAR;
    }
}

// ================== Utils of parseRequestLine() ==================

/**
 * @brief Parses the raw URI and extracts the path and query string.
 */
void http::Request::parseRawUri()
{
    const static char QUERY_SEPARATOR = '?';
    const std::string::size_type QUERY_START = rawUri_.find(QUERY_SEPARATOR);

    if (QUERY_START != std::string::npos)
    {
        path_ = rawUri_.substr(0, QUERY_START);
        queryString_ = rawUri_.substr(QUERY_START + 1);
    }
    else
    {
        path_ = rawUri_;
        queryString_.clear();
    }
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
    return (version == http::HTTP_VERSION_1_1 ||
        version == http::HTTP_VERSION_1_0
    );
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
        method == "PUT" || method == "HEAD" || method == "OPTIONS")
        return (true);

    return (false);
}

/**
 * @brief Validates the parsed HTTP request line.
 *
 * Checks whether the request method and HTTP version are valid.
 * If the HTTP version is invalid, the given status is set to
 * HTTP_VERSION_NOT_SUPPORTED.
 *
 * @param status Reference to the HTTP status code updated when validation fails.
 *
 * @return true if the request line is valid, false otherwise.
 */

bool http::Request::isRequestLineValid(http_status &status) const
{
    if (!isMethodValid(method_)) 
	{
		status = HTTP_BAD_REQUEST;
		return (false);
	}

    if (!isVersionValid(version_))
    {
        status = HTTP_VERSION_NOT_SUPPORTED;
        return (false);
    }

    return (true);
}

// ================== Utils of processHeader() ==================

/**
 * @brief Validates the Host header for HTTP/1.1 requests.
 *
 * HTTP/1.1 requires the presence of the Host header. If it is missing,
 * the request is considered invalid.
 *
 * @param status Reference where the HTTP error code will be stored.
 * 
 * @return true if the Host header is valid, false otherwise.
 */
bool http::Request::isHostHeaderValid(http_status& status)
{
    if (
        version_ == HTTP_VERSION_1_1 && 
        headers_.find(HOST_HEADER) == headers_.end()
    )
    {
        status = HTTP_BAD_REQUEST;
        return (false);
    }

    return (true);
}

/**
 * @brief Extracts and validates the Content-Length header.
 *
 * @param status Reference where the HTTP error code will be stored.
 * 
 * @return true if Content-Length is valid or absent, false otherwise.
 */
bool http::Request::extractContentLength(http_status &status)
{
    if (headers_.find(CONTENT_LENGTH_HEADER) != headers_.end())
    {
        if (!parseContentLengthValue(
                headers_[CONTENT_LENGTH_HEADER],
                contentLength_
            ))
        {
            status = HTTP_BAD_REQUEST;
            return (false);
        }
    }

    return (true);
}

/**
 * @brief Validates body requirements for specific HTTP methods.
 *
 * POST and PUT requests must include either a Content-Length header
 * or a Transfer-Encoding header. If neither is present, the request
 * is rejected.
 *
 * @param status Reference where the HTTP error code will be stored.
 * 
 * @return true if body requirements are satisfied, false otherwise.
 */
bool http::Request::isBodyRequirementsValid(http_status &status)
{
    if (method_ == "POST" || method_ == "PUT")
    {
        if (
            headers_.find(CONTENT_LENGTH_HEADER) == headers_.end() && 
            headers_.find(TRANSFER_ENCODING_HEADER) == headers_.end()
        )
        {
            status = HTTP_LENGTH_REQUIRED;
            return (false);
        }
    }

    return (true);
}

/**
 * @brief Extracts and validates the Transfer-Encoding header.
 * 
 * @param status Reference used to store the HTTP error status when the
 *               header validation fails.
 *
 * @return true  If the header is valid or not present.
 * @return false If the header combination is invalid or unsupported.
 */
bool http::Request::extractTransferEncoding(http_status &status)
{
    if (headers_.find(TRANSFER_ENCODING_HEADER) != headers_.end())
    {
        if (headers_.find(CONTENT_LENGTH_HEADER) != headers_.end())
        {
            status = HTTP_BAD_REQUEST;
            return (false);
        }

        const std::string transferEncoding = headers_[TRANSFER_ENCODING_HEADER];

        if (transferEncoding == TRANSFER_ENCODING_CHUNKED) isChunked_ = true;
        else
        {
            status = HTTP_NOT_IMPLEMENTED;
            return (false);
        }
    }

    return (true);
}

/**
 * @brief Determines whether the connection should use keep-alive.
 */
void http::Request::determineKeepAliveStatus()
{
    if (headers_.find(CONNECTION_HEADER) != headers_.end())
    {
        if (headers_[CONNECTION_HEADER] == CONNECTION_CLOSE) keepAlive_ = false;
        else if (headers_[CONNECTION_HEADER] == CONNECTION_OPEN) keepAlive_ = true;
        else  keepAlive_ = (version_ == HTTP_VERSION_1_1);
    }
    else keepAlive_ = (version_ == HTTP_VERSION_1_1);
}

// ===================== Getters && Setters =====================

/**
 * @brief Returns the parsed Content-Length value.
 *
 * @return Content length in bytes.
 */
size_t http::Request::getContentLength() const
{
    return (contentLength_);
}

/**
 * @brief Checks whether the request uses chunked transfer encoding.
 *
 * @return true if Transfer-Encoding is chunked.
 */
bool http::Request::getIsChunked() const
{
    return (isChunked_);
}

/**
 * @brief Returns the request body.
 *
 * @return Const reference to the body buffer.
 */
const std::string & http::Request::getBody() const
{
    return (body_);
}

/**
 * @brief Returns the current body size.
 *
 * @return Body size in bytes.
 */
size_t http::Request::getBodySize() const
{
    return (body_.size());
}

/**
 * @brief Returns the normalized request path.
 *
 * @return Request path without query string.
 */
const std::string & http::Request::getPath() const
{
    return (path_);
}

/**
 * @brief Returns the HTTP protocol version.
 *
 * @return Version string from the request line.
 */
const std::string & http::Request::getVersion() const
{
    return (version_);
}

/**
 * @brief Returns the HTTP method.
 *
 * @return Method string from the request line.
 */
const std::string & http::Request::getMethod() const
{
    return (method_);
}

/**
 * @brief Returns the URI query string.
 *
 * @return Query string without the leading question mark.
 */
const std::string & http::Request::getQueryString() const
{
    return (queryString_);
}

/**
 * @brief Checks whether the connection should stay alive.
 *
 * @return true if keep-alive is enabled for this request.
 */
bool http::Request::getKeepAlive() const
{
    return (keepAlive_);
}

/**
 * @brief Returns the raw Cookie header value.
 *
 * @return Raw cookie header string.
 */
const std::string & http::Request::getRawCookies() const
{
    return (rawCookies_);
}

/**
 * @brief Returns one parsed cookie value.
 *
 * @param name Cookie name to look up.
 *
 * @return Cookie value, or an empty string if missing.
 */
std::string http::Request::getCookie(const std::string& name) const
{
    std::map<std::string, std::string>::const_iterator it = cookies_.find(name);

    if (it == cookies_.end())
        return ("");

    return (it->second);
}

/**
 * @brief Checks whether a parsed cookie exists.
 *
 * @param name Cookie name to look up.
 *
 * @return true if the cookie is present.
 */
bool http::Request::hasCookie(const std::string& name) const
{
    return (cookies_.find(name) != cookies_.end());
}

/**
 * @brief Returns all parsed cookies.
 *
 * @return Const reference to the cookie map.
 */
const std::map<std::string, std::string> & http::Request::getCookies() const
{
    return (cookies_);
}

/**
 * @brief Returns all parsed request headers.
 *
 * @return Const reference to the header map.
 */
const std::map<std::string, std::string> & http::Request::getHeaders() const
{
    return (headers_);
}

/**
 * @brief Returns one parsed header value.
 *
 * @param key Lowercase header name to look up.
 *
 * @return Header value, or an empty string if missing.
 */
std::string http::Request::getHeader(const std::string& key) const
{
    std::map<std::string, std::string>::
    const_iterator it = headers_.find(key);

    if (it == headers_.end())
        return ("");

    return (it->second);
}

/**
 * @brief Replaces the request body.
 *
 * @param body New body contents.
 */
void http::Request::setBody(const std::string & body)
{
    body_ = body;
}

/**
 * @brief Appends bytes to the request body.
 *
 * @param chunk Body chunk to append.
 */
void http::Request::appendBody(const std::string& chunk)
{
    body_.append(chunk);
}


// ======= Display Function =======

void http::Request::display(std::ostream& os) const
{
    os << "----- Request Debug -----\n";
    os << "method_: " << method_ << "\n";
    os << "rawUri_: " << rawUri_ << "\n";
    os << "path_: " << path_ << "\n";
    os << "queryString_: " << queryString_ << "\n";
    os << "version_: " << version_ << "\n";
    os << "keepAlive_: " << (keepAlive_ ? "true" : "false") << "\n";
    os << "isChunked_: " << (isChunked_ ? "true" : "false") << "\n";
    os << "contentLength_: " << contentLength_ << "\n";

    os << "headers_:\n";
    std::map<std::string, std::string>::const_iterator hit = headers_.begin();
    for (; hit != headers_.end(); ++hit)
    {
        os << "    [" << hit->first << "] = " << hit->second << "\n";
    }

    os << "cookies_:\n";
    std::map<std::string, std::string>::const_iterator cit = cookies_.begin();
    for (; cit != cookies_.end(); ++cit)
    {
        os << "    [" << cit->first << "] = " << cit->second << "\n";
    }

    os << "body_: " << body_ << "\n";
    os << "-------------------------" << std::endl;
}
