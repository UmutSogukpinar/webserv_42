#include "server/context/connection/Connection.hpp"
#include "config/directives/Location.hpp"
#include "constants/HttpConstants.hpp"

/**
 * @brief Builds a configured redirect response for the resolved location.
 */
void Connection::handleRedirect()
{
    const int status = location_->getRedirectCode().getValue();
    const std::string& target = location_->getRedirectUrl().getValue();

    const bool isValidStatus =
        status == HTTP_MOVED_PERMANENTLY ||
        status == HTTP_FOUND ||
        status == HTTP_SEE_OTHER ||
        status == HTTP_TEMPORARY_REDIRECT ||
        status == HTTP_PERMANENT_REDIRECT;

    if (target.empty() || !isValidStatus)
    {
        setError(HTTP_INTERNAL_SERVER_ERROR);
        return ;
    }

    beginResponse(static_cast<http_status>(status));
    response_.setHeader(http::response::LOCATION_HEADER, target);
    response_.setHeader(
        http::response::CONTENT_LENGTH_HEADER,
        http::response::EMPTY_CONTENT_LENGTH
    );
    finalizeResponse();
}

/**
 * @brief Checks whether a directory URL is missing its trailing slash.
 */
bool Connection::shouldRedirectDirectory(
    const std::string& requestPath
) const
{
    static const char PATH_SEPARATOR = '/';

    return (
        !requestPath.empty() &&
        requestPath[requestPath.length() - 1] != PATH_SEPARATOR
    );
}

/**
 * @brief Redirects a directory URL to its trailing-slash form.
 */
void Connection::buildDirectoryRedirectResponse(
    const std::string& requestPath
)
{
    beginResponse(HTTP_MOVED_PERMANENTLY);
    response_.setHeader(
        http::response::LOCATION_HEADER,
        requestPath + "/"
    );
    response_.setHeader(
        http::response::CONTENT_LENGTH_HEADER,
        http::response::EMPTY_CONTENT_LENGTH
    );
    finalizeResponse();
}
