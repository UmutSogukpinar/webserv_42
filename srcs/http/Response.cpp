// ===== Custom includes =====
#include "../../includes/http/Response.hpp"
#include "../../includes/utils/utils.hpp"

// ================== Constructor & Destructor ==================

// TODO: Implement more status codes IF needed
/**
 * @brief Constructor for the Response class.
 * 
 * Initializes default status code, reason phrase, and status map.
 */
http::Response::Response() : statusCode_(HTTP_OK), body_(""), reasonPhrase_("OK")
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

	// Set reason phrase based on status code (lookup in map)
	std::map<int, std::string>::iterator it = statusMap_.find(statusCode);
	if (it != statusMap_.end())
		reasonPhrase_ = it->second;
	else
		reasonPhrase_ = "Unknown";

	// Default HTML error page
	if ((statusCode >= 400 && statusCode < 600) && body_.empty())
	{
		// Build the HTML error page
		std::ostringstream oss;
		oss << "<html><body><h1>" << statusCode_ << " " << reasonPhrase_ << "</h1></body></html>";
		body_ = oss.str();

		// Set the headers
		std::ostringstream len;
		len << body_.size();
		headers_["Content-Length"] = len.str();
		headers_["Content-Type"] = "text/html";
	}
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
	headers_[key] = value;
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
	// Set the body
	body_ = body;

	// Update Content-Length header
	std::ostringstream len;
	len << body.size();
	headers_["Content-Length"] = len.str();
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
	res << "HTTP/1.1 " << statusCode_ << " " << reasonPhrase_ << "\r\n";

	// Add headers
	for (std::map<std::string, std::string>::const_iterator it = headers_.begin(); it != headers_.end(); ++it)
		res << it->first << ": " << it->second << "\r\n";

	res << "\r\n" << body_; // ? Blank line to separate headers from body

	return (res.str());
}

/**
 * @brief Initializes the HTTP status code to reason-phrase mapping.
 *
 * @note The map keys are HTTP status codes (e.g., 200, 404, 500),
 *       and the values are their associated reason phrases.
 */
void http::Response::initStatusCode()
{
    // 2xx Success
    statusMap_[HTTP_OK] = "OK";
    statusMap_[HTTP_CREATED] = "Created";
    statusMap_[HTTP_NO_CONTENT] = "No Content";

    // 3xx Redirection
    statusMap_[HTTP_MOVED_PERMANENTLY] = "Moved Permanently";
    statusMap_[HTTP_FOUND] = "Found";
    statusMap_[HTTP_NOT_MODIFIED] = "Not Modified";
    statusMap_[HTTP_TEMPORARY_REDIRECT] = "Temporary Redirect";

    // 4xx Client Error
    statusMap_[HTTP_BAD_REQUEST] = "Bad Request";
    statusMap_[HTTP_UNAUTHORIZED] = "Unauthorized";
    statusMap_[HTTP_FORBIDDEN] = "Forbidden";
    statusMap_[HTTP_NOT_FOUND] = "Not Found";
    statusMap_[HTTP_METHOD_NOT_ALLOWED] = "Method Not Allowed";
    statusMap_[HTTP_LENGTH_REQUIRED] = "Length Required";
    statusMap_[HTTP_PAYLOAD_TOO_LARGE] = "Payload Too Large";
    statusMap_[HTTP_URI_TOO_LONG] = "URI Too Long";
    statusMap_[HTTP_UNSUPPORTED_MEDIA_TYPE] = "Unsupported Media Type";

    // 5xx Server Error
    statusMap_[HTTP_INTERNAL_SERVER_ERROR] = "Internal Server Error";
    statusMap_[HTTP_NOT_IMPLEMENTED] = "Not Implemented";
    statusMap_[HTTP_VERSION_NOT_SUPPORTED] = "HTTP Version Not Supported";
}

/**
 * @brief Reset the HTTP response to its initial empty state.
 */
void http::Response::reset()
{
	statusCode_ = HTTP_OK;
	body_.clear();
	headers_.clear();
}
