#include <unistd.h>

#include "../../includes/utils/utils.hpp"
#include "../../includes/CGIHandler.hpp"
#include "../../includes/http/Request.hpp"
#include "../../includes/config/directives/Location.hpp"


// ========== Constructors & Destructor ==========

CGIHandler::CGIHandler()
    : request_(NULL),
    location_(NULL),
    argv_(NULL),
    envp_(NULL)
{}

CGIHandler::CGIHandler(
    const http::Request* request,
    const cfg::Location* location
)
    : request_(request),
      location_(location),
      argv_(NULL),
      envp_(NULL)
{
    inputPipe_[pipe::READ_END] = fd::INVALID_FD;
    inputPipe_[pipe::WRITE_END] = fd::INVALID_FD;
    outputPipe_[pipe::READ_END] = fd::INVALID_FD;
    outputPipe_[pipe::WRITE_END] =  fd::INVALID_FD;

    parseLocationAndRequest();
}

CGIHandler::~CGIHandler()
{
    closePipes();
    freeResources();
}


void CGIHandler::run()
{
    setupScriptPath();
    buildEnvVariables();
    executeScript();
}

static std::string joinPath(
    const std::string &left,
    const std::string &right
)
{
    static const char SLASH = '/';
    if (left.empty()) return (right);
    if (right.empty()) return (left);

    const bool leftEndsWithSlash = left[left.length() - 1] == SLASH;
    const bool rightStartsWithSlash = right[0] == SLASH;

    if (leftEndsWithSlash && rightStartsWithSlash)
        return (left + right.substr(1));
    if (!leftEndsWithSlash && !rightStartsWithSlash)
        return (left + "/" + right);

    return (left + right);
}

void CGIHandler::setupScriptPath()
{
    scriptPath_ = joinPath(root_, scriptName_);
}

void CGIHandler::buildEnvVariables()
{
    envVariables_.clear();

    if (!request_)
        return ;

    envVariables_["GATEWAY_INTERFACE"] = "CGI/1.1";
    envVariables_["REQUEST_METHOD"] = request_->getMethod();
    envVariables_["QUERY_STRING"] = queryString_;
    envVariables_["PATH_INFO"] = pathInfo_;
    envVariables_["SCRIPT_NAME"] = scriptName_;
    envVariables_["SCRIPT_FILENAME"] = scriptPath_;
    envVariables_["SERVER_PROTOCOL"] = request_->getVersion();

    if (!cgiPass_.empty())
        envVariables_["CGI_PASS"] = cgiPass_;

    if (!cookies_.empty())
        envVariables_["HTTP_COOKIE"] = cookies_;

    addContentEnvVariables();
    addHeaderEnvVariables();
}

void CGIHandler::parseLocationAndRequest()
{
    // TODO: throw exception
    if (!request_ || !location_)  return ;

    root_ = location_->getRoot().getValue();
    cookies_ = request_->getRawCookies();
    cgiPass_ = location_->getCgiPass().getValue();
    queryString_ = request_->getQueryString();

    parsePathInfo();
}

// ============ Utils of buildEnvVariables() ============

void CGIHandler::addContentEnvVariables()
{
    std::string contentType;
    std::string contentLength;

    contentType = request_->getHeader("content-type");
    contentLength = request_->getHeader("content-length");

    if (!contentType.empty())
        envVariables_["CONTENT_TYPE"] = contentType;
    if (!contentLength.empty())
        envVariables_["CONTENT_LENGTH"] = contentLength;
}

static std::string toCgiHeaderName(const std::string &headerName)
{
    std::string result = "HTTP_";
    std::string::size_type i = 0;
    char c;

    while (i < headerName.length())
    {
        c = headerName[i];
        if (c == '-')
            result += '_';
        else if (c >= 'a' && c <= 'z')
            result += static_cast<char>(c - 'a' + 'A');
        else
            result += c;
        ++i;
    }

    return (result);
}

void CGIHandler::addHeaderEnvVariables()
{
    const std::map<std::string, std::string> &headers = request_->getHeaders();
    std::map<std::string, std::string>::const_iterator it = headers.begin();

    for (; it != headers.end(); ++it)
    {
        const std::string &name = it->first;
        const std::string &value = it->second;

        if (value.empty()) continue;
        if (name == "content-type"
            || name == "content-length"
            || name == "cookie"
        )
            continue;

        envVariables_[toCgiHeaderName(name)] = value;
    }
}

// ============ Utils of parseLocationAndRequest() ============

bool CGIHandler::parsePathInfo()
{
    const std::string &requestPath = request_->getPath();
    std::size_t endPos;
    std::size_t extensionStartPos;

    if (requestPath.empty()) return (false);
    if (!findScriptEnd(endPos, extensionStartPos)) return (false);

    scriptName_ = requestPath.substr(0, endPos);

    if (endPos > extensionStartPos)
        scriptExtension_ = requestPath.substr(
            extensionStartPos,
            endPos - extensionStartPos
        );

    if (endPos < requestPath.length())
        pathInfo_ = requestPath.substr(endPos);

    return (true);
}

bool CGIHandler::findScriptEnd(
    std::size_t &endPos,
    std::size_t &extensionStartPos
)
{
    const std::vector<ConfigValue<std::string> > &extensions =
        location_->getCgiExtensions();
    const std::string &requestPath = request_->getPath();
    static const char SLASH = '/';

    std::vector<ConfigValue<std::string> >::const_iterator extensionIt =
        extensions.begin();

    for (; extensionIt != extensions.end(); ++extensionIt)
    {
        const std::string &extension = extensionIt->getValue();

        if (extension.empty())
            continue;

        std::size_t pos = requestPath.find(extension);
        while (pos != std::string::npos)
        {
            std::size_t nextPos = pos + extension.length();

            if (nextPos == requestPath.length()
                || requestPath[nextPos] == SLASH)
            {
                extensionStartPos = pos;
                endPos = nextPos;
                return (true);
            }
            pos = requestPath.find(extension, pos + 1);
        }
    }
    return (false);
}

// ================== utils of destructor ==================

void CGIHandler::closeFd(int& fd)
{
    if (fd != fd::INVALID_FD)
    {
        close(fd);
        fd = fd::INVALID_FD;
    }
}

void CGIHandler::closePipe(int pipeFd[2])
{
    closeFd(pipeFd[pipe::READ_END]);
    closeFd(pipeFd[pipe::WRITE_END]);
}

void CGIHandler::closePipes()
{
    closePipe(inputPipe_);
    closePipe(outputPipe_);
}

void CGIHandler::freeResources()
{
    freeArgv(envp_);
    freeArgv(argv_);
    envp_ = NULL;
    argv_ = NULL;
}
