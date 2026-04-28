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

CGIHandler::~CGIHandler()
{
    closePipes();
    freeResources();
}

/**
 * @brief Prepares the CGI handler for request execution.
 * 
 * This method resets the internal state of the CGI handler and sets up the
 * necessary information from the provided HTTP request and location configuration.
 */
void CGIHandler::arrangeForNextRequest(
    const http::Request* request,
    const cfg::Location* location
)
{
    reset();

    request_ = request;
    location_ = location;

    parseLocationAndRequest();

}

/**
 * @brief Resets the internal state of the CGI handler.
 * 
 * This method closes any open pipes, frees allocated resources, and clears
 * all member variables to prepare the CGI handler for the next request.
**/
void CGIHandler::reset()
{
    closePipes();
    freeResources();

    output_.clear();
    errorOutput_.clear();
    scriptPath_.clear();
    scriptName_.clear();
    scriptExtension_.clear();
    pathInfo_.clear();
    queryString_.clear();
    cookies_.clear();
    cgiPass_.clear();

    request_ = NULL;
    location_ = NULL;
}

/**
 * @brief Executes the CGI script based on the current configuration and request.
 * 
 * This method sets up the script path, builds the necessary environment variables,
 * and executes the CGI script. The output and error output from the script execution
 * can be retrieved using the corresponding getter methods.
**/
void CGIHandler::run()
{
    setupScriptPath();
    buildEnvVariables();
    executeScript();
}

/**
 * @brief Joins two paths together.

 * @param left The left part of the path.
 * @param right The right part of the path.
 * 
 * @return The joined path.
 */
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

/**
 * @brief Sets up the full path to the CGI script based on the root and script name.
**/
void CGIHandler::setupScriptPath()
{
    scriptPath_ = joinPath(root_, scriptName_);
}

/**
 * @brief Builds the environment variables for the CGI script execution.
**/
void CGIHandler::buildEnvVariables()
{
    envVariables_.clear();

    if (!request_) return ;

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

/**
 * @brief Parses the location configuration and HTTP request to extract necessary
 * information for CGI execution.
 */
void CGIHandler::parseLocationAndRequest()
{
    if (!request_ || !location_)  return ;

    root_ = location_->getRoot().getValue();
    cookies_ = request_->getRawCookies();
    cgiPass_ = location_->getCgiPass().getValue();
    queryString_ = request_->getQueryString();

    parsePathInfo();
}

// ============ Utils of buildEnvVariables() ============

/**
 * @brief Adds content-related environment variables for the CGI script execution.
**/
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

/**
 * @brief Converts an HTTP header name to the corresponding CGI environment variable name.
 * 
 * For example, "content-type" would be converted to "HTTP_CONTENT_TYPE".
 * 
 * @param headerName The original HTTP header name.
 * 
 * @return The transformed CGI environment variable name.
**/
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

/** 
 * @brief Adds header-related environment variables for the CGI script execution.
**/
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

/**
 * @brief Parses the request path to extract the CGI script name and path information.
 *
 * This method identifies the end of the script name and the start of the script extension
 * within the request path, allowing for proper handling of CGI script execution.
 *
 * @return true if the path information is successfully parsed, false otherwise.
**/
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


/**
 * @brief Finds the end position of the CGI script in the request path.
 * 
 * This method searches for the configured CGI extensions in the request path and
 * determines the end position of the script name and the start position of the script extension.
 * 
 * @param endPos Output parameter that will hold the end position of the script name.
 * @param extensionStartPos Output parameter that will hold the start position of the script extension.
 * 
 * @return true if a valid script end is found, false otherwise.
**/
bool CGIHandler::findScriptEnd(
    std::size_t &endPos,
    std::size_t &extensionStartPos
)
{
    const std::vector<ConfigValue<std::string> > &
        extensions =location_->getCgiExtensions();
    const std::string &requestPath = request_->getPath();
    static const char SLASH = '/';

    std::vector<ConfigValue<std::string> >::const_iterator extensionIt =
        extensions.begin();

    for (; extensionIt != extensions.end(); ++extensionIt)
    {
        const std::string &extension = extensionIt->getValue();

        if (extension.empty()) continue;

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

/**
 * @brief Closes both ends of a pipe.
 *
 * This method takes an array representing a pipe (with read and write ends)
 * and closes both file descriptors.
 *
 * @param pipeFd An array of two integers 
 * representing the read and write ends of the pipe.
**/
void CGIHandler::closePipe(int pipeFd[2])
{
    closeFd(pipeFd[pipe_io::READ_END]);
    closeFd(pipeFd[pipe_io::WRITE_END]);
}

/**
 * @brief Closes the input and output pipes used for CGI communication.
**/
void CGIHandler::closePipes()
{
    closePipe(inputPipe_);
    closePipe(outputPipe_);
}

/**
 * @brief Frees the memory allocated for the environment variables.
**/
void CGIHandler::freeResources()
{
    freeArgv(envp_);
    freeArgv(argv_);
    envp_ = NULL;
    argv_ = NULL;
}

// ================== Setters & Getters ==================

void CGIHandler::setRequest(const http::Request* request)
{
    request_ = request;
}

void CGIHandler::setLocation(const cfg::Location* location)
{
    location_ = location;
}