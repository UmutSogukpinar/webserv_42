#include <set>
#include <cerrno>
#include <fstream>
#include <sstream>
#include <unistd.h>
#include <sys/stat.h>


#include "../../includes/server/context/Connection.hpp"
#include "../../includes/config/directives/Location.hpp"
#include "../../includes/server/process/UploadHandler.hpp"
#include "../../includes/utils/utils.hpp"

/**
 * @brief Maps unlink() errno values to HTTP statuses.
 *
 * @param err errno captured after unlink() fails.
 *
 * @return HTTP status code representing the filesystem failure.
 */
static int statusFromUnlinkErrno(int err)
{
    if (err == ENOENT || err == ENOTDIR)
        return (HTTP_NOT_FOUND);
    if (err == EACCES || err == EPERM || err == EISDIR)
        return (HTTP_FORBIDDEN);
    return (HTTP_INTERNAL_SERVER_ERROR);
}

/**
 * @brief Handles an HTTP OPTIONS request for the current location.
 *
 * The response body is empty and the status is set to 204 No Content.
 */
void Connection::handleOptions()
{
    beginResponse(HTTP_NO_CONTENT);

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

/**
 * @brief Handles an HTTP DELETE request for the requested resource.
 */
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

    if (unlink(fullPath.c_str()) != 0)
    {
        setError(statusFromUnlinkErrno(errno));
        return ;
    }

    beginResponse(HTTP_NO_CONTENT);
    response_.setHeader("Content-Length", "0");
    finalizeResponse();
}

/**
 * @brief Handles an HTTP POST request used for file uploads.
 */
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
        const std::string filename = UploadHandler::handleUpload(
                                        request_.getBody(), uploadPath, type
                                    );

        std::string body = "Uploaded: " + filename + "\n";

        beginResponse(HTTP_CREATED);
        response_.setHeader("Content-Type", "text/plain");
        response_.setBody(body);

        finalizeResponse();
    }
    catch (const UploadHandler::UploadException& e)
    {
        if (e.getCode() == UploadHandler::UPLOAD_CONFLICT)
            setError(HTTP_CONFLICT);
        else if (e.getCode() == UploadHandler::UPLOAD_INTERNAL)
            setError(HTTP_INTERNAL_SERVER_ERROR);
        else
            setError(HTTP_FORBIDDEN);
    }
}

/**
 * @brief Handles an HTTP PUT request by creating or replacing a static file.
 */
void Connection::handlePut()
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

    UploadHandler::PutResult result;
    try
    {
        result = UploadHandler::handlePut(request_.getBody(), fullPath);
    }
    catch (const UploadHandler::PutException& e)
    {
        if (e.getCode() == UploadHandler::PUT_CONFLICT)
            setError(HTTP_CONFLICT);
        else if (e.getCode() == UploadHandler::PUT_INTERNAL)
            setError(HTTP_INTERNAL_SERVER_ERROR);
        else
            setError(HTTP_FORBIDDEN);
        return ;
    }

    if (result == UploadHandler::PUT_REPLACED)
    {
        beginResponse(HTTP_NO_CONTENT);
        response_.setHeader("Content-Length", "0");
    }
    else
    {
        beginResponse(HTTP_CREATED);
        response_.setHeader("Content-Length", "0");
    }
    finalizeResponse();
}

/**
 * @brief Handles an HTTP GET request.
 */
void Connection::handleGet()
{
    handleGetHead(false);
}

/**
 * @brief Handles an HTTP HEAD request.
 */
void Connection::handleHead()
{
    handleGetHead(true);
}

/**
 * @brief Handles shared GET and HEAD request logic.
 *
 * @param isHead True when handling HEAD, false when handling GET.
 */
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

/**
 * @brief Handles GET or HEAD requests targeting a directory.
 *
 * Redirects missing trailing slashes, attempts to serve an index file, builds
 * an autoindex page when enabled, or returns 403 Forbidden otherwise.
 *
 * @param requestPath Original request path from the client.
 * @param fullPath Resolved filesystem path of the directory.
 * @param isHead True when handling HEAD, false when handling GET.
 */
void Connection::handleDirectoryGetHead(
    const std::string& requestPath,
    const std::string& fullPath,
    bool isHead
)
{
    bool isThereAutoIndex = location_->getAutoIndex().getValue();

    if (shouldRedirectDirectory(requestPath))
    {
        buildDirectoryRedirectResponse(requestPath);
        return ;
    }

    if (tryServeIndexFile(fullPath, isHead))
        return ;

    if (isThereAutoIndex)
    {
        buildAutoIndexResponse(fullPath, requestPath, isHead);
        return ;
    }

    setError(HTTP_FORBIDDEN);
}

/**
 * @brief Checks whether a directory request should be redirected.
 *
 * @param requestPath Original request path from the client.
 *
 * @return True if a redirect is required, false otherwise.
 */
bool Connection::shouldRedirectDirectory(const std::string& requestPath) const
{
    char SLASH = '/';

    return (
        !requestPath.empty() &&
        requestPath[requestPath.length() - 1] != SLASH
    );
}

/**
 * @brief Builds a 301 redirect response for a directory path.
 *
 * Adds a trailing slash to the Location header and finalizes an empty
 * 301 Moved Permanently response.
 *
 * @param requestPath Original directory request path.
 */
void Connection::buildDirectoryRedirectResponse(const std::string& requestPath)
{
    beginResponse(HTTP_MOVED_PERMANENTLY);
    response_.setHeader("Location", requestPath + "/");
    response_.setHeader("Content-Length", "0");
    finalizeResponse();
}

/**
 * @brief Attempts to resolve and serve an index file from a directory.
 *
 * If an index file exists, builds the file response immediately.
 *
 * @param fullPath Resolved filesystem path of the directory.
 * @param isHead True when handling HEAD, false when handling GET.
 *
 * @return True if an index file was served, false otherwise.
 */
bool Connection::tryServeIndexFile(const std::string& fullPath, bool isHead)
{
    std::string indexPath;

    if (!resolveIndexFile(fullPath, indexPath)) return (false);

    buildFileResponse(indexPath, isHead);
    return (true);
}

/**
 * @brief Serves a regular file for GET or HEAD.
 *
 * @param fullPath Resolved filesystem path of the file.
 * @param isHead True when handling HEAD, false when handling GET.
 */
void Connection::handleFileGetHead(const std::string& fullPath, bool isHead)
{
    if (!isReadablePath(fullPath))
    {
        setError(HTTP_FORBIDDEN);
        return ;
    }

    buildFileResponse(fullPath, isHead);
}

/**
 * @brief Builds a successful file response.
 *
 * @param fullPath Resolved filesystem path of the file.
 * @param isHead True when handling HEAD, false when handling GET.
 */
void Connection::buildFileResponse(const std::string& fullPath, bool isHead)
{
    size_t size = 0;
    std::string body;

    if (!loadFile(fullPath, body, size))
    {
        setError(HTTP_FORBIDDEN);
        return ;
    }

    beginResponse(HTTP_OK);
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

/**
 * @brief Reads a file's complete binary content.
 *
 * @param path Filesystem path to read.
 * @param out Destination for file contents.
 *
 * @return true if the file was opened and read.
 */
static bool readFileContent(const std::string& path, std::string& out)
{
    std::ifstream file(path.c_str(), std::ios::in | std::ios::binary);

    if (!file.is_open()) return (false);

    std::ostringstream buffer;

    buffer << file.rdbuf();
    out = buffer.str();

    return (true);
}

/**
 * @brief Loads a regular file while reporting its size.
 *
 * Rejects non-regular files and files above the configured static size limit.
 *
 * @param path Filesystem path to load.
 * @param out Destination for file contents.
 * @param size Destination for the file size in bytes.
 *
 * @return true if the file was loaded.
 */
bool Connection::loadFile(
    const std::string& path,
    std::string& out,
    size_t& size
) const
{
    struct stat st;
    const int MAX_FILE_SIZE_BYTES = 10 * SizeUnit::MB;

    if (!getPathStat(path, st)) return (false);

    if (!isRegularFileMode(st.st_mode)) return (false);

    size = static_cast<size_t>(st.st_size);

    if (size > MAX_FILE_SIZE_BYTES) return (false);

    return (readFileContent(path, out));
}
