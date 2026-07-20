#include <fstream>
#include <sys/stat.h>
#include <unistd.h>

#include "../../includes/utils/utils.hpp"
#include "../../includes/cgi/CGIError.hpp"
#include "../../includes/cgi/CGIHandler.hpp"
#include "../../includes/constants/HttpConstants.hpp"
#include "server/context/connection/Connection.hpp"
#include "../../includes/config/directives/Location.hpp"
#include "../../includes/config/directives/Server.hpp"


Connection::MethodHandlerMap 
Connection::staticMethodHandlers_ = Connection::createStaticMethodHandlers();

/**
 * @brief Processes the resolved HTTP request.
 *
 * If the connection already has an error status, request processing is skipped
 * so an error response can be generated instead.
 *
 * CGI requests are delegated to the CGI handler. Non-CGI requests continue
 * through the static request processing path.
 */
void Connection::processRequest()
{
    const int SUCCESS_STATUS_THRESHOLD = 300;
    keepAlive_ = request_.getKeepAlive();
    shouldClose_ = !keepAlive_;

    if (status_ >= SUCCESS_STATUS_THRESHOLD)
    {
        if (outputBuffer_.empty())
            buildErrorResponse(status_);

        return ;
    }

    if (!location_)
    {
        setError(HTTP_INTERNAL_SERVER_ERROR);
        return ;
    }

    if (isCgiRequest())
    {
        if (!isMethodAllowed(request_.getMethod()))
        {
            buildMethodNotAllowedResponse();
            return ;
        }

        processCgi();
        return ;
    }

    processStaticRequest();
}

// ====================== Utils of process() ======================

/**
 * @brief Executes the current request through the CGI handler.
 *
 * Prepares the CGI handler with the current request and location, starts
 * CGI execution, and moves the connection to the writing state.
 */
void Connection::processCgi()
{
    try
    {
        cgi_.arrangeForNextRequest(&request_, location_);
        cgi_.startAsync();
    }
    catch (const CGIError& e)
    {
        setError(static_cast<http_status>(e.getStatusCode()));
        return ;
    }
    catch (const std::exception&)
    {
        setError(HTTP_INTERNAL_SERVER_ERROR);
        return ;
    }

    state_ = CGI_RUNNING;
}

/**
 * @brief Finalizes CGI output when the CGI handler has completed.
 *
 * @return true if CGI completed or produced an error response, false if it is
 * still running.
 */
bool Connection::finalizeCgiIfReady()
{
    try
    {
        if (!cgi_.isComplete()) return (false);
        buildCgiResponseFromOutput(cgi_.getOutput());
    }
    catch (const CGIError& e)
    {
        setError(static_cast<http_status>(e.getStatusCode()));
    }
    catch (const std::exception&)
    {
        setError(HTTP_INTERNAL_SERVER_ERROR);
    }

    return (true);
}

/**
 * @brief Checks whether the running CGI process exceeded its timeout.
 *
 * @return true if timeout handling produced an error response.
 */
bool Connection::checkCgiTimeout()
{
    try
    {
        cgi_.enforceTimeout();
    }
    catch (const CGIError& e)
    {
        setError(static_cast<http_status>(e.getStatusCode()));
        return (true);
    }
    catch (const std::exception&)
    {
        setError(HTTP_INTERNAL_SERVER_ERROR);
        return (true);
    }

    return (false);
}

/**
 * @brief Processes a non-CGI request.
 *
 * This function handles the static request path and moves the connection
 * to the writing state once processing is ready to produce a response.
 */
void Connection::processStaticRequest()
{
    const std::string method = request_.getMethod();

    if (location_->doesHaveReturn())
    {
        handleRedirect();
        return ;
    }

    if (method == METHOD_OPTIONS)
    {
        handleOptions();
        return ;
    }

    if (!isMethodAllowed(method))
    {
        buildMethodNotAllowedResponse();
        return ;
    }

    if (!dispatchStaticMethod(method))
        setError(HTTP_NOT_IMPLEMENTED);
}

// =============  Method Functions =============

/**
 * @brief Dispatches a static request method to its handler.
 *
 * @param method HTTP method name from the parsed request.
 *
 * @return true if a handler was found and called.
 */
bool Connection::dispatchStaticMethod(const std::string& method)
{
    MethodHandlerMap::const_iterator
    methodMap = staticMethodHandlers_.find(method);

    if (methodMap == staticMethodHandlers_.end()) return (false);

    MethodHandler handler = methodMap->second;
    (this->*handler)();

    return (true);
}

/**
 * @brief Builds the static method dispatch table.
 *
 * @return Map from HTTP method names to member handler functions.
 */
std::map<std::string, Connection::MethodHandler>
Connection::createStaticMethodHandlers()
{
    std::map<std::string, Connection::MethodHandler> handlers;

    handlers[METHOD_GET] = &Connection::handleGet;
    handlers[METHOD_HEAD] = &Connection::handleHead;
    handlers[METHOD_POST] = &Connection::handlePost;
    handlers[METHOD_DELETE] = &Connection::handleDelete;
    handlers[METHOD_PUT] = &Connection::handlePut;
    handlers[METHOD_OPTIONS] = &Connection::handleOptions;

    return (handlers);
}

// ====================== Static processing helpers ======================

/**
 * @brief Checks whether a method is allowed by the resolved location.
 *
 * HEAD is accepted when GET is allowed.
 *
 * @param method HTTP method name to check.
 *
 * @return true if the method may be processed.
 */
bool Connection::isMethodAllowed(const std::string& method) const
{
    if (!location_) return (false);

    const std::set<std::string>& allowed =
        location_->getAcceptedMethods().getValue();

    if (method == METHOD_HEAD && allowed.find(METHOD_GET) != allowed.end())
        return (true);

    return (allowed.find(method) != allowed.end());
}

/**
 * @brief Builds a 405 Method Not Allowed response.
 *
 * The Allow header is populated from the resolved location's method set.
 */
void Connection::buildMethodNotAllowedResponse()
{
    beginResponse(HTTP_METHOD_NOT_ALLOWED);

    static const std::string DELIMITER = ", ";
    std::string strAllowList;
    const std::set<std::string>&
    allowed = location_->getAcceptedMethods().getValue();

    std::set<std::string>::const_iterator methodIt = allowed.begin();
    for (; methodIt != allowed.end(); ++methodIt)
    {
        if (!strAllowList.empty())
            strAllowList += DELIMITER;

        strAllowList += *methodIt;
    }

    if (!strAllowList.empty())
        response_.setHeader(http::response::ALLOW_HEADER, strAllowList);

    finalizeResponse();
}

/**
 * @brief Builds a configured redirect response for the resolved location.
 */
void Connection::handleRedirect()
{
    const int status = location_->getRedirectCode().getValue();
    const std::string& target = location_->getRedirectUrl().getValue();

    if (target.empty() ||
        (status != HTTP_MOVED_PERMANENTLY &&
        status != HTTP_FOUND &&
        status != HTTP_SEE_OTHER &&
        status != HTTP_TEMPORARY_REDIRECT &&
        status != HTTP_PERMANENT_REDIRECT)
    )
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
 * @brief Checks whether a request path contains path traversal.
 *
 * @param path Request path to inspect.
 *
 * @return true if the path contains traversal markers.
 */
bool Connection::isPathTraversal(const std::string& path) const
{
    static const char TRAVERSAL_MARKER[] = "..";

    return (path.find(TRAVERSAL_MARKER) != std::string::npos);
}


/**
 * @brief Resolves an index file inside a directory.
 *
 * @param dirPath Directory path to search.
 * @param outPath Destination for the first matching index file.
 *
 * @return true if an index file was found.
 */
bool Connection::resolveIndexFile(const std::string& dirPath, std::string& outPath) const
{
    if (!location_) return (false);

    const std::vector<ConfigValue<std::string> >& indexes =
        location_->getIndexes();

    for (size_t i = 0; i < indexes.size(); ++i)
    {
        const std::string candidate = joinPath(dirPath, indexes[i].getValue());
        if (isRegularFile(candidate))
        {
            outPath = candidate;
            return (true);
        }
    }

    return (false);
}

/**
 * @brief Guesses a MIME type from a filesystem path extension.
 *
 * @param path Filesystem path to inspect.
 *
 * @return MIME type string, defaulting to application/octet-stream.
 */
std::string Connection::guessContentType(const std::string& path) const
{
    static const char EXTENSION_SEPARATOR = '.';

    const std::string::size_type dot = path.find_last_of(EXTENSION_SEPARATOR);
    if (dot == std::string::npos) return (http::mime::DEFAULT_TYPE);

    const std::string ext = toLower(path.substr(dot + 1));

    for (std::size_t i = 0; i < http::mime::TYPE_COUNT; ++i)
    {
        if (ext == http::mime::TYPES[i].extension)
            return (http::mime::TYPES[i].contentType);
    }

    return (http::mime::DEFAULT_TYPE);
}

// ====================== Error response ======================

/**
 * @brief Builds an error response, using a configured custom page if present.
 *
 * @param status HTTP error status code to emit.
 */
void Connection::buildErrorResponse(http_status status)
{
    beginResponse(status);

    if (!server_ && listener_)
        server_ = resolveMatchedServer();

    const std::map<uint16_t, ConfigValue<std::string> >* pages = NULL;
    if (location_) pages = &location_->getErrorPages();
    else if (server_) pages = &server_->getErrorPages();

    if (pages)
    {
        std::map<uint16_t, ConfigValue<std::string> >::const_iterator it =
            pages->find(static_cast<uint16_t>(status));

        if (it != pages->end())
        {
            std::string body;
            size_t size = 0;
            const std::string pagePath = buildFilesystemPath(it->second.getValue());
            if (loadFile(pagePath, body, size))
            {
                response_.setBody(body);
                response_.setHeader(
                    http::response::CONTENT_TYPE_HEADER,
                    http::mime::HTML
                );
            }
        }
    }

    finalizeResponse();
}

/**
 * @brief Resets and initializes the response object with a status code.
 *
 * @param status HTTP status code for the response.
 */
void Connection::beginResponse(http_status status)
{
    response_.reset();
    response_.setStatus(status);
}

/**
 * @brief Builds a filesystem path for a request path.
 *
 * Uses the matched location root when available, falling back to the server
 * root and then the request path itself.
 *
 * @param requestPath Path from the parsed request.
 *
 * @return Resolved filesystem path.
 */
std::string Connection::buildFilesystemPath(const std::string& requestPath) const
{
    static const std::string::size_type PATH_PREFIX_POSITION = 0;
    static const char ROOT_PATH[] = "/";

    std::string root;
    if (location_) root = location_->getRoot().getValue();
    if (root.empty() && server_) root = server_->getRoot().getValue();

    if (root.empty()) return (requestPath);

    std::string relative = requestPath;
    if (location_)
    {
        const std::string locPath = location_->getPath().getValue();
        if (!locPath.empty() &&
            requestPath.find(locPath) == PATH_PREFIX_POSITION)
            relative = requestPath.substr(locPath.length());

        if (relative.empty()) relative = ROOT_PATH;
    }

    return (joinPath(root, relative));
}

/**
 * @brief Serializes the response and moves the connection to writing state.
 */
void Connection::finalizeResponse()
{
    response_.setVersion(request_.getVersion());

    if (keepAlive_)
        response_.setHeader(
            http::response::CONNECTION_HEADER,
            http::CONNECTION_OPEN
        );
    else
        response_.setHeader(
            http::response::CONNECTION_HEADER,
            http::CONNECTION_CLOSE
        );

    outputBuffer_ = response_.build();
    state_ = WRITING;
}
