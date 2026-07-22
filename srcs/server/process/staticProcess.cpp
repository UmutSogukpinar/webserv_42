#include <set>
#include <cerrno>
#include <fcntl.h>
#include <fstream>
#include <sstream>
#include <unistd.h>
#include <sys/stat.h>


#include "server/context/connection/Connection.hpp"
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
    struct stat st;

    if (!getPathStat(fullPath, st) || !isRegularFileMode(st.st_mode))
    {
        setError(HTTP_FORBIDDEN);
        return ;
    }

    closeResponseFile();

    if (!isHead && st.st_size > 0)
    {
        responseFileFd_ = open(fullPath.c_str(), O_RDONLY);
        if (responseFileFd_ < 0)
        {
            setError(HTTP_FORBIDDEN);
            return ;
        }
        responseFileSize_ = st.st_size;
        responseFileOffset_ = 0;
    }

    beginResponse(HTTP_OK);
    response_.setHeader("Content-Type", guessContentType(fullPath));
    response_.setBody("");
    response_.setHeader("Content-Length", toStr(st.st_size));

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
 * Used for small buffered resources such as configured error pages. Static
 * GET/HEAD responses use sendfile() instead of this buffered helper.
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
    const int MAX_BUFFERED_FILE_SIZE_BYTES = 10 * SizeUnit::MB;

    if (!getPathStat(path, st)) return (false);

    if (!isRegularFileMode(st.st_mode)) return (false);

    size = static_cast<size_t>(st.st_size);

    if (size > MAX_BUFFERED_FILE_SIZE_BYTES) return (false);

    return (readFileContent(path, out));
}
