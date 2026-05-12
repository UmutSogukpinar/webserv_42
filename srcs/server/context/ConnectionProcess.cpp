#include <algorithm>
#include <dirent.h>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h>

#include "../../includes/server/context/Connection.hpp"
#include "../../includes/cgi/CGIHandler.hpp"
#include "../../includes/cgi/CGIError.hpp"
#include "../../includes/config/directives/Location.hpp"
#include "../../includes/config/directives/Server.hpp"
#include "../../includes/server/process/UploadHandler.hpp"
#include "../../includes/utils/utils.hpp"

namespace
{
    static std::string joinPath(const std::string& left, const std::string& right)
    {
        static const char SLASH = '/';

        if (left.empty()) return (right);
        if (right.empty()) return (left);

        const bool leftEndsWithSlash = left[left.length() - 1] == SLASH;
        const bool rightStartsWithSlash = right[0] == SLASH;

        if (leftEndsWithSlash && rightStartsWithSlash)
            return (left + right.substr(1));
        if (!leftEndsWithSlash && !rightStartsWithSlash)
            return (left + std::string(1, SLASH) + right);

        return (left + right);
    }

    static bool isDirectory(const std::string& path)
    {
        struct stat st;
        if (stat(path.c_str(), &st) != 0) return (false);
        return (S_ISDIR(st.st_mode));
    }

    static bool isRegularFile(const std::string& path)
    {
        struct stat st;
        if (stat(path.c_str(), &st) != 0) return (false);
        return (S_ISREG(st.st_mode));
    }
}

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
    static const int SUCCESS_STATUS_THRESHOLD = 300;
    keepAlive_ = request_.getKeepAlive();
    shouldClose_ = !keepAlive_;

    if (status_ >= SUCCESS_STATUS_THRESHOLD)
    {
        if (outputBuffer_.empty()) buildErrorResponse(status_);
        return ;
    }

    if (!location_)
    {
        setError(HTTP_INTERNAL_SERVER_ERROR);
        return ;
    }

    if (isCgiRequest())
    {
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
        cgi_.run();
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

    const std::string output = cgi_.getOutput();
    if (output.empty())
    {
        setError(HTTP_BAD_GATEWAY);
        return ;
    }

    if (output.find("HTTP/") == 0)
    {
        outputBuffer_ = output;
        state_ = WRITING;
        return ;
    }

    response_.reset();
    response_.setStatus(HTTP_OK);

    std::string body;
    std::string headerBlock;
    const std::string HEADER_END = "\r\n\r\n";
    const std::string LINE_END = "\r\n";

    const size_t headerEndPos = output.find(HEADER_END);
    if (headerEndPos != std::string::npos)
    {
        headerBlock = output.substr(0, headerEndPos);
        body = output.substr(headerEndPos + HEADER_END.length());
    }
    else
    {
        body = output;
    }

    std::istringstream headerStream(headerBlock);
    std::string line;
    while (std::getline(headerStream, line))
    {
        if (!line.empty() && line[line.length() - 1] == '\r')
            line.erase(line.length() - 1);
        if (line.empty()) continue;

        const std::string::size_type colonPos = line.find(':');
        if (colonPos == std::string::npos) continue;

        std::string key = trim(line.substr(0, colonPos));
        std::string value = trim(line.substr(colonPos + 1));

        if (toLower(key) == "status")
        {
            std::istringstream statusStream(value);
            int code = HTTP_OK;
            statusStream >> code;
            response_.setStatus(code);
            continue;
        }

        response_.setHeader(key, value);
    }

    if (request_.getMethod() == "HEAD")
        response_.setHeader("Content-Length", toStr(body.size()));
    else
        response_.setBody(body);

    finalizeResponse();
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

    if (method == "OPTIONS")
    {
        handleOptions();
        return ;
    }

    if (!isMethodAllowed(method))
    {
        buildMethodNotAllowedResponse();
        return ;
    }

    if (method == "GET" || method == "HEAD")
    {
        handleGetHead(method == "HEAD");
        return ;
    }

    if (method == "POST")
    {
        handlePost();
        return ;
    }

    if (method == "DELETE")
    {
        handleDelete();
        return ;
    }

    setError(HTTP_NOT_IMPLEMENTED);
}

// ====================== Static processing helpers ======================

bool Connection::isMethodAllowed(const std::string& method) const
{
    if (!location_) return (false);

    const std::vector<ConfigValue<std::string> >& allowed =
        location_->getAcceptedMethods();

    for (size_t i = 0; i < allowed.size(); ++i)
    {
        if (allowed[i].getValue() == method) return (true);
    }

    if (method == "HEAD")
    {
        for (size_t i = 0; i < allowed.size(); ++i)
        {
            if (allowed[i].getValue() == "GET") return (true);
        }
    }

    return (false);
}

void Connection::handleOptions()
{
    response_.reset();
    response_.setStatus(HTTP_NO_CONTENT);

    std::string allow;
    const std::vector<ConfigValue<std::string> >& allowed =
        location_->getAcceptedMethods();

    bool hasGet = false;
    bool hasHead = false;
    bool hasOptions = false;

    for (size_t i = 0; i < allowed.size(); ++i)
    {
        const std::string& method = allowed[i].getValue();

        if (!allow.empty()) allow += ", ";
        allow += method;

        if (method == "GET") hasGet = true;
        if (method == "HEAD") hasHead = true;
        if (method == "OPTIONS") hasOptions = true;
    }

    if (hasGet && !hasHead)
    {
        if (!allow.empty()) allow += ", ";
        allow += "HEAD";
    }

    if (!hasOptions)
    {
        if (!allow.empty()) allow += ", ";
        allow += "OPTIONS";
    }

    if (!allow.empty()) response_.setHeader("Allow", allow);
    response_.setHeader("Content-Length", "0");
    finalizeResponse();
}

void Connection::buildMethodNotAllowedResponse()
{
    response_.reset();
    response_.setStatus(HTTP_METHOD_NOT_ALLOWED);

    std::string allow;
    const std::vector<ConfigValue<std::string> >& allowed =
        location_->getAcceptedMethods();

    for (size_t i = 0; i < allowed.size(); ++i)
    {
        if (!allow.empty()) allow += ", ";
        allow += allowed[i].getValue();
    }

    if (!allow.empty()) response_.setHeader("Allow", allow);
    finalizeResponse();
}

void Connection::handleRedirect()
{
    const int status = location_->getRedirectCode().getValue();
    const std::string& target = location_->getRedirectUrl().getValue();

    if (target.empty() ||
        status != HTTP_MOVED_PERMANENTLY &&
        status != HTTP_FOUND &&
        status != HTTP_SEE_OTHER &&
        status != HTTP_TEMPORARY_REDIRECT &&
        status != HTTP_PERMANENT_REDIRECT)
    {
        setError(HTTP_INTERNAL_SERVER_ERROR);
        return ;
    }

    response_.reset();
    response_.setStatus(status);
    response_.setHeader("Location", target);
    response_.setHeader("Content-Length", "0");

    finalizeResponse();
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
        if (!requestPath.empty() && requestPath[requestPath.length() - 1] != '/')
        {
            response_.reset();
            response_.setStatus(HTTP_MOVED_PERMANENTLY);
            response_.setHeader("Location", requestPath + "/");
            response_.setHeader("Content-Length", "0");
            finalizeResponse();
            return ;
        }

        std::string indexPath;
        if (resolveIndexFile(fullPath, indexPath))
        {
            const std::string contentType = guessContentType(indexPath);
            size_t size = 0;
            std::string body;

            if (!loadFile(indexPath, body, size))
            {
                setError(HTTP_FORBIDDEN);
                return ;
            }

            response_.reset();
            response_.setStatus(HTTP_OK);
            response_.setHeader("Content-Type", contentType);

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
            return ;
        }

        if (location_->getAutoIndex().getValue())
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
            return ;
        }

        setError(HTTP_FORBIDDEN);
        return ;
    }

    if (access(fullPath.c_str(), R_OK) != 0)
    {
        setError(HTTP_FORBIDDEN);
        return ;
    }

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
        setError(HTTP_FORBIDDEN);
        return ;
    }

    response_.reset();
    response_.setStatus(HTTP_NO_CONTENT);
    response_.setHeader("Content-Length", "0");
    finalizeResponse();
}

bool Connection::isPathTraversal(const std::string& path) const
{
    return (path.find("..") != std::string::npos);
}

std::string Connection::buildFilesystemPath(const std::string& requestPath) const
{
    std::string root;
    if (location_) root = location_->getRoot().getValue();
    if (root.empty() && server_) root = server_->getRoot().getValue();

    if (root.empty()) return (requestPath);

    std::string relative = requestPath;
    if (location_)
    {
        const std::string locPath = location_->getPath().getValue();
        if (!locPath.empty() && requestPath.find(locPath) == 0)
            relative = requestPath.substr(locPath.length());

        if (relative.empty()) relative = "/";
    }

    return (joinPath(root, relative));
}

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

// 10485760 is a 10MB file size limit.
bool Connection::loadFile(const std::string& path, std::string& out, size_t& size) const
{
    struct stat st;
    if (stat(path.c_str(), &st) != 0) return (false);
    if (!S_ISREG(st.st_mode)) return (false);

    size = static_cast<size_t>(st.st_size);

    if (size > 10485760) return (false);

    std::ifstream file(path.c_str(), std::ios::in | std::ios::binary);
    if (!file.is_open()) return (false);

    std::ostringstream buffer;
    buffer << file.rdbuf();
    out = buffer.str();
    return (true);
}

std::string Connection::buildAutoIndex(const std::string& dirPath, const std::string& uriPath) const
{
    DIR* dir = opendir(dirPath.c_str());
    if (!dir) return ("");

    std::vector<std::string> entries;
    struct dirent* entry = NULL;
    while ((entry = readdir(dir)) != NULL)
    {
        const std::string name = entry->d_name;
        if (name == "." || name == "..") continue;
        entries.push_back(name);
    }
    closedir(dir);

    std::sort(entries.begin(), entries.end());

    std::ostringstream html;
    std::string base = uriPath;
    if (base.empty()) base = "/";
    if (base[base.length() - 1] != '/') base += "/";

    html << "<html><head><title>Index of " << base
         << "</title></head><body>";
    html << "<h1>Index of " << base << "</h1><hr><pre>";

    for (size_t i = 0; i < entries.size(); ++i)
    {
        const std::string& name = entries[i];
        const std::string full = joinPath(dirPath, name);
        const bool isDir = isDirectory(full);
        const std::string display = isDir ? name + "/" : name;

        html << "<a href=\"" << base << display << "\">"
             << display << "</a>\n";
    }

    html << "</pre><hr></body></html>";
    return (html.str());
}

std::string Connection::guessContentType(const std::string& path) const
{
    const std::string::size_type dot = path.find_last_of('.');
    if (dot == std::string::npos) return ("application/octet-stream");

    const std::string ext = toLower(path.substr(dot + 1));

    if (ext == "html" || ext == "htm") return ("text/html");
    if (ext == "css") return ("text/css");
    if (ext == "js") return ("application/javascript");
    if (ext == "json") return ("application/json");
    if (ext == "txt") return ("text/plain");
    if (ext == "png") return ("image/png");
    if (ext == "jpg" || ext == "jpeg") return ("image/jpeg");
    if (ext == "gif") return ("image/gif");
    if (ext == "svg") return ("image/svg+xml");
    if (ext == "ico") return ("image/x-icon");
    if (ext == "pdf") return ("application/pdf");

    return ("application/octet-stream");
}

// ====================== Error response ======================

void Connection::buildErrorResponse(http_status status)
{
    response_.reset();
    response_.setStatus(status);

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
                response_.setHeader("Content-Type", "text/html");
            }
        }
    }

    finalizeResponse();
}

void Connection::finalizeResponse()
{
    if (keepAlive_)
        response_.setHeader("Connection", "keep-alive");
    else
        response_.setHeader("Connection", "close");

    outputBuffer_ = response_.build();
    state_ = WRITING;
}

// ================ Getter & Setter ================
