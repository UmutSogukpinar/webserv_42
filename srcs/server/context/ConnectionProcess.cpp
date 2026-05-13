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
#include "../../includes/utils/utils.hpp"


Connection::MethodHandlerMap Connection::staticMethodHandlers_ =
    Connection::createStaticMethodHandlers();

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

    if (request_.getMethod() == METHOD_HEAD)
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

bool Connection::dispatchStaticMethod(const std::string& method)
{
    MethodHandlerMap::const_iterator
    methodMap = staticMethodHandlers_.find(method);

    if (methodMap == staticMethodHandlers_.end()) return (false);

    MethodHandler handler = methodMap->second;
    (this->*handler)();

    return (true);
}

std::map<std::string, Connection::MethodHandler>
Connection::createStaticMethodHandlers()
{
    std::map<std::string, Connection::MethodHandler> handlers;

    handlers[METHOD_GET] = &Connection::handleGet;
    handlers[METHOD_HEAD] = &Connection::handleHead;
    handlers[METHOD_POST] = &Connection::handlePost;
    handlers[METHOD_DELETE] = &Connection::handleDelete;
    handlers[METHOD_OPTIONS] = &Connection::handleOptions;

    return (handlers);
}

// ====================== Static processing helpers ======================

bool Connection::isMethodAllowed(const std::string& method) const
{
    if (!location_) return (false);

    const std::set<std::string>&
    allowed = location_->getAcceptedMethods().getValue();

    if (method == METHOD_HEAD)
    {
        for (std::set<std::string>::const_iterator methodIt = allowed.begin();
             methodIt != allowed.end(); ++methodIt)
        {
            if (*methodIt == METHOD_GET)
                return (true);
        }
    }

    std::set<std::string>::const_iterator methodIt = allowed.begin();
    for (; methodIt != allowed.end(); ++methodIt)
    {
        if (*methodIt == method) return (true);
    }

    return (false);
}


void Connection::buildMethodNotAllowedResponse()
{
    response_.reset();
    response_.setStatus(HTTP_METHOD_NOT_ALLOWED);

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
        response_.setHeader("Allow", strAllowList);

    finalizeResponse();
}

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

    response_.reset();
    response_.setStatus(status);
    response_.setHeader("Location", target);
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

