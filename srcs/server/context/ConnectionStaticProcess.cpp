#include <set>
#include <unistd.h>
#include <dirent.h>

#include "../../includes/server/context/Connection.hpp"
#include "../../includes/config/directives/Location.hpp"
#include "../../includes/server/process/UploadHandler.hpp"
#include "../../includes/utils/utils.hpp"

/**
 * @brief Handles an HTTP OPTIONS request for the current location.
 *
 * The response body is empty and the status is set to 204 No Content.
 */
void Connection::handleOptions()
{
    response_.reset();
    response_.setStatus(HTTP_NO_CONTENT);

    static const std::string DELIMITER = ", ";
    std::string allow = "";
    const std::set<std::string>&
    allowed = location_->getAcceptedMethods().getValue();

    std::set<std::string>::const_iterator methodIt = allowed.begin();
    for (; methodIt != allowed.end(); ++methodIt)
    {
        if (!allow.empty()) allow += DELIMITER;
        allow += *methodIt;
    }

    if (allowed.count(METHOD_GET) && !allowed.count(METHOD_HEAD))
    {
        if (!allow.empty()) allow += DELIMITER;
        allow += METHOD_HEAD;
    }

    if (!allowed.count(METHOD_OPTIONS))
    {
        if (!allow.empty()) allow += DELIMITER;
        allow += METHOD_OPTIONS;
    }

    if (!allow.empty()) response_.setHeader("Allow", allow);

    response_.setHeader("Content-Length", "0");
    finalizeResponse();
}

void Connection::handleDelete()
{
    const std::string requestPath = request_.getPath();
    if (isPathTraversal(requestPath))
    {
        setError(HTTP_FORBIDDEN);
        return ;
    }

    const std::string fullPath = buildFilesystemPath(requestPath);
    if (fullPath.empty())
    {
        setError(HTTP_INTERNAL_SERVER_ERROR);
        return ;
    }

    if (!isRegularFile(fullPath))
    {
        if (isDirectory(fullPath))
            setError(HTTP_FORBIDDEN);
        else
            setError(HTTP_NOT_FOUND);
        return ;
    }

    // TODO: Check errno codes
    if (unlink(fullPath.c_str()) != 0)
    {
        setError(HTTP_FORBIDDEN);
        return ;
    }

    response_.reset();
    response_.setStatus(HTTP_NO_CONTENT);
    response_.setHeader("Content-Length", "0");
    finalizeResponse();
}

void Connection::handlePost()
{
    if (!location_->isUploadEnabled())
    {
        setError(HTTP_FORBIDDEN);
        return ;
    }

    try
    {
        const std::string contentType =
            request_.getHeader("content-type");
        const std::string type = contentType.empty()
            ? "application/octet-stream"
            : contentType;

        const std::string uploadPath = location_->getUploadPath().getValue();
        const std::string filename =
            UploadHandler::handleUpload(request_.getBody(), uploadPath, type);

        std::string body = "Uploaded: " + filename + "\n";

        response_.reset();
        response_.setStatus(HTTP_CREATED);
        response_.setHeader("Content-Type", "text/plain");
        response_.setBody(body);

        finalizeResponse();
    }
    catch (const std::exception&)
    {
        setError(HTTP_INTERNAL_SERVER_ERROR);
    }
}

void Connection::handleGet()
{
    handleGetHead(false);
}

void Connection::handleHead()
{
    handleGetHead(true);
}

void Connection::handleGetHead(bool isHead)
{
    const std::string requestPath = request_.getPath();

    if (isPathTraversal(requestPath))
    {
        setError(HTTP_FORBIDDEN);
        return ;
    }

    const std::string fullPath = buildFilesystemPath(requestPath);
    if (fullPath.empty())
    {
        setError(HTTP_INTERNAL_SERVER_ERROR);
        return ;
    }

    if (!isDirectory(fullPath) && !isRegularFile(fullPath))
    {
        setError(HTTP_NOT_FOUND);
        return ;
    }

    if (isDirectory(fullPath))
    {
        handleDirectoryGetHead(requestPath, fullPath, isHead);
        return ;
    }

    handleFileGetHead(fullPath, isHead);
}

// ================= Utils of handleGetHead() =================

void Connection::handleDirectoryGetHead(
    const std::string& requestPath,
    const std::string& fullPath,
    bool isHead
)
{
    if (shouldRedirectDirectory(requestPath))
    {
        buildDirectoryRedirectResponse(requestPath);
        return ;
    }

    if (tryServeIndexFile(fullPath, isHead))
        return ;

    if (location_->getAutoIndex().getValue())
    {
        buildAutoIndexResponse(fullPath, requestPath, isHead);
        return ;
    }

    setError(HTTP_FORBIDDEN);
}

bool Connection::shouldRedirectDirectory(const std::string& requestPath) const
{
    char SLASH = '/';

    return (
        !requestPath.empty() &&
        requestPath[requestPath.length() - 1] != SLASH
    );
}

void Connection::buildDirectoryRedirectResponse(const std::string& requestPath)
{
    response_.reset();
    response_.setStatus(HTTP_MOVED_PERMANENTLY);
    response_.setHeader("Location", requestPath + "/");
    response_.setHeader("Content-Length", "0");
    finalizeResponse();
}

bool Connection::tryServeIndexFile(const std::string& fullPath, bool isHead)
{
    std::string indexPath;

    if (!resolveIndexFile(fullPath, indexPath))
        return (false);

    buildFileResponse(indexPath, isHead);
    return (true);
}

void Connection::buildAutoIndexResponse(
    const std::string& fullPath,
    const std::string& requestPath,
    bool isHead
)
{
    const std::string listing = buildAutoIndex(fullPath, requestPath);

    response_.reset();
    response_.setStatus(HTTP_OK);
    response_.setHeader("Content-Type", "text/html");

    if (isHead)
    {
        response_.setBody("");
        response_.setHeader("Content-Length", toStr(listing.size()));
    }
    else
    {
        response_.setBody(listing);
    }

    finalizeResponse();
}

void Connection::handleFileGetHead(const std::string& fullPath, bool isHead)
{
    if (!isReadablePath(fullPath))
    {
        setError(HTTP_FORBIDDEN);
        return ;
    }

    buildFileResponse(fullPath, isHead);
}

void Connection::buildFileResponse(const std::string& fullPath, bool isHead)
{
    size_t size = 0;
    std::string body;

    if (!loadFile(fullPath, body, size))
    {
        setError(HTTP_FORBIDDEN);
        return ;
    }

    response_.reset();
    response_.setStatus(HTTP_OK);
    response_.setHeader("Content-Type", guessContentType(fullPath));

    if (isHead)
    {
        response_.setBody("");
        response_.setHeader("Content-Length", toStr(size));
    }
    else
    {
        response_.setBody(body);
    }

    finalizeResponse();
}
