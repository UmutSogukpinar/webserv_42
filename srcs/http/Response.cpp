// ===== Custom includes =====
#include "../../includes/http/Response.hpp"
#include "../../includes/constants/HttpConstants.hpp"
#include "../../includes/utils/utils.hpp"

// ================== Constructor & Destructor ==================

/**
 * @brief Constructor for the Response class.
 * 
 * Initializes default status code, reason phrase, and status map.
 */
http::Response::Response()
	: statusCode_(HTTP_OK),
	  version_(HTTP_VERSION_1_1),
	  body_(""),
	  reasonPhrase_("OK")
{
	initStatusCode();
}

/**
 * @brief Destructor for the Response class.
 * 
 * Cleans up resources used by the response.
 */
http::Response::~Response() {}

// ========================== Methods ==========================

/**
 * @brief Sets the HTTP status code and reason phrase for the response.
 * 
 * If the status code indicates an error (4xx or 5xx) and the body is empty,
 * a default HTML error page is generated.
 * 
 * @param statusCode (int): The HTTP status code to set.
 * 
 * @return void
 */
void http::Response::setStatus(int statusCode)
{
	// Set status code
	statusCode_ = statusCode;
	reasonPhrase_ = getReasonPhrase(statusCode);

	// Default HTML error page
	if ((statusCode >= 400 && statusCode < 600) && body_.empty())
	{
		body_ = buildDefaultErrorPage(statusCode_);

		// Set the headers
		std::ostringstream len;
		len << body_.size();
		headers_["Content-Length"] = len.str();
		headers_["Content-Type"] = "text/html";
	}
}

/**
 * @brief Selects the protocol version used in the response status line.
 *
 * Unsupported or unavailable request versions fall back to HTTP/1.1.
 *
 * @param version HTTP version received in the request line.
 */
void http::Response::setVersion(const std::string& version)
{
	if (version == HTTP_VERSION_1_0)
		version_ = HTTP_VERSION_1_0;
	else
		version_ = HTTP_VERSION_1_1;
}

/**
 * @brief Resolves the HTTP reason phrase for a status code.
 *
 * Falls back to "Unknown" when the status code is not part of the
 * built-in map.
 *
 * @param statusCode (int): The HTTP status code to resolve.
 *
 * @return std::string: The reason phrase associated with the status code.
 */
std::string http::Response::getReasonPhrase(int statusCode) const
{
	std::map<int, std::string>::const_iterator it = statusMap_.find(statusCode);

	if (it == statusMap_.end()) return ("Unknown");

	return (it->second);
}

/**
 * @brief Builds the built-in HTML error page for a status code.
 *
 * The page is generated entirely in memory and mirrors the simple
 * nginx-style fallback layout used by the project.
 *
 * @param statusCode (int): The HTTP status code to display.
 *
 * @return std::string: The generated HTML body.
 */
std::string http::Response::buildDefaultErrorPage(int statusCode) const
{
	const std::string reason = getReasonPhrase(statusCode);
	const std::string statusLine = toStr(statusCode) + " " + reason;

	std::string page;
	page += "<html>\r\n";
	page += "<head><title>" + statusLine + "</title></head>\r\n";
	page += "<body>\r\n";
	page += "<center><h1>" + statusLine + "</h1></center>\r\n";
	page += "<hr><center>webserv</center>\r\n";
	page += "</body>\r\n";
	page += "</html>\r\n";
	return (page);
}

/**
 * @brief Sets a header key-value pair for the response.
 * 
 * @param key (const std::string &): The header key.
 * @param value (const std::string &): The header value.
 * 
 * @return void
 */
void http::Response::setHeader(const std::string &key, const std::string &value)
{
	if (toLower(key) == "set-cookie")
	{
		addSetCookie(value);
		return ;
	}
	headers_[key] = value;
}

/**
 * @brief Adds one Set-Cookie header value.
 *
 * @param cookie Complete Set-Cookie header value.
 */
void http::Response::addSetCookie(const std::string &cookie)
{
	if (!cookie.empty())
		setCookies_.push_back(cookie);
}

void http::Response::setCookie(
	const std::string &name,
	const std::string &value
)
{
	if (name.empty()) return ;
	addSetCookie(name + "=" + value);
}

/**
 * @brief Sets the body of the HTTP response.
 * 
 * @param body (const std::string &): The body content to set.
 * 
 * @return void
 */
void http::Response::setBody(const std::string &body)
{
	body_ = body;

	std::ostringstream len;
	len << body.size();
	headers_[response::CONTENT_LENGTH_HEADER] = len.str();
}

/**
 * @brief Builds the complete HTTP response string.
 * 
 * @return std::string: The complete HTTP response.
 */
std::string http::Response::build() const
{
	// Build the response string
	std::ostringstream res;
	res << version_ << response::STATUS_SEPARATOR
		<< statusCode_ << response::STATUS_SEPARATOR
		<< reasonPhrase_ << response::LINE_END;

	// Add headers
	for (std::map<std::string, std::string>::const_iterator it = headers_.begin(); it != headers_.end(); ++it)
		res << it->first << response::FIELD_SEPARATOR
			<< it->second << response::LINE_END;
	for (std::vector<std::string>::const_iterator it = setCookies_.begin(); it != setCookies_.end(); ++it)
		res << response::SET_COOKIE_HEADER << response::FIELD_SEPARATOR
			<< *it << response::LINE_END;

	res << response::LINE_END << body_;

	return (res.str());
}

/**
 * @brief Initializes the HTTP status code to reason-phrase mapping.
 *
 * @note The map keys are HTTP status codes (1xx to 5xx),
 *       and the values are their associated reason phrases.
 */
void http::Response::initStatusCode()
{
    // 1xx Informational
    statusMap_[HTTP_CONTINUE] = "Continue";

    // 2xx Success
    statusMap_[HTTP_OK] = "OK";
    statusMap_[HTTP_CREATED] = "Created";
    statusMap_[HTTP_NO_CONTENT] = "No Content";

    // 3xx Redirection
    statusMap_[HTTP_MOVED_PERMANENTLY] = "Moved Permanently";
    statusMap_[HTTP_FOUND] = "Found";
	statusMap_[HTTP_SEE_OTHER] = "See Other";
    statusMap_[HTTP_NOT_MODIFIED] = "Not Modified";
    statusMap_[HTTP_TEMPORARY_REDIRECT] = "Temporary Redirect";
	statusMap_[HTTP_PERMANENT_REDIRECT] = "Permanent Redirect";

    // 4xx Client Error
    statusMap_[HTTP_BAD_REQUEST] = "Bad Request";
    statusMap_[HTTP_UNAUTHORIZED] = "Unauthorized";
    statusMap_[HTTP_FORBIDDEN] = "Forbidden";
    statusMap_[HTTP_NOT_FOUND] = "Not Found";
    statusMap_[HTTP_METHOD_NOT_ALLOWED] = "Method Not Allowed";
    statusMap_[HTTP_REQUEST_TIMEOUT] = "Request Timeout";
    statusMap_[HTTP_CONFLICT] = "Conflict";
    statusMap_[HTTP_LENGTH_REQUIRED] = "Length Required";
    statusMap_[HTTP_PAYLOAD_TOO_LARGE] = "Payload Too Large";
    statusMap_[HTTP_URI_TOO_LONG] = "URI Too Long";
    statusMap_[HTTP_UNSUPPORTED_MEDIA_TYPE] = "Unsupported Media Type";
    statusMap_[HTTP_HEADERS_TOO_LARGE] = "Request Header Fields Too Large";

    // 5xx Server Error
    statusMap_[HTTP_INTERNAL_SERVER_ERROR] = "Internal Server Error";
    statusMap_[HTTP_NOT_IMPLEMENTED] = "Not Implemented";
    statusMap_[HTTP_BAD_GATEWAY] = "Bad Gateway";
    statusMap_[HTTP_SERVICE_UNAVAILABLE] = "Service Unavailable";
    statusMap_[HTTP_GATEWAY_TIMEOUT] = "Gateway Timeout";
    statusMap_[HTTP_VERSION_NOT_SUPPORTED] = "HTTP Version Not Supported";
}

/**
 * @brief Reset the HTTP response to its initial empty state.
 */
void http::Response::reset()
{
	statusCode_ = HTTP_OK;
	version_ = HTTP_VERSION_1_1;
	reasonPhrase_ = getReasonPhrase(HTTP_OK);
	body_.clear();
	headers_.clear();
	setCookies_.clear();
	
}
