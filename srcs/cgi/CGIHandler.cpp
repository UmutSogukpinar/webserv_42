#include <cstring>
#include <unistd.h>
#include <sys/stat.h>

#include "../../includes/config/directives/Location.hpp"
#include "../../includes/cgi/CGIHandler.hpp"
#include "../../includes/cgi/CGIError.hpp"
#include "../../includes/http/Request.hpp"
#include "../../includes/utils/utils.hpp"


// ========== Constructors & Destructor ==========

CGIHandler::CGIHandler()
    : request_(NULL),
    location_(NULL),
    argv_(NULL),
    envp_(NULL),
    cgiPid_(fd::INVALID_FD),
    bodyWritten_(0),
    inputClosed_(true),
    outputClosed_(true),
    childExited_(true),
    immediateIoWork_(false),
    childStatus_(0),
    startedAt_(0)
{
    inputPipe_[pipe_io::READ_END] = fd::INVALID_FD;
    inputPipe_[pipe_io::WRITE_END] = fd::INVALID_FD;
    outputPipe_[pipe_io::READ_END] = fd::INVALID_FD;
    outputPipe_[pipe_io::WRITE_END] = fd::INVALID_FD;

    setupExtensionMap();
}

CGIHandler::~CGIHandler()
{
    closePipes();
    freeResources();
}

// ===================== Setup Methods =====================

/**
 * @brief Sets up the map of CGI executables based on file extensions.
 */
void CGIHandler::setupExtensionMap()
{
    cgiExecutables_.clear();
    cgiExecutables_[".py"] = "/usr/bin/python3";
    cgiExecutables_[".php"] = "/usr/bin/php-cgi";
    cgiExecutables_[".js"] = "/usr/bin/node";
}

// ====================== Utils to execute cgi ======================

/**
 * @brief Prepares the CGI handler for request execution.
 * 
 * This method resets the internal state of the CGI handler and sets up the
 * necessary information from the provided HTTP request 
 * and location configuration.
 * 
 * @param request   A pointer to the HTTP request that will be processed
 *                  by the CGI handler.
 * @param location  A pointer to the location 
 *                  configuration for the CGI handler.
 * 
 * @throws CGIError if the request or location is null.
 * @throws CGIError if there is an error during the setup process.
 * 
 */
void CGIHandler::arrangeForNextRequest(
    const http::Request* request,
    const cfg::Location* location
)
{
    reset();

    if (!request)
        throw CGIError(
            CGIError::INVALID_REQUEST,
            HTTP_INTERNAL_SERVER_ERROR,
            "CGI request is null"
        );

    if (!location)
        throw CGIError(
            CGIError::INVALID_LOCATION,
            HTTP_INTERNAL_SERVER_ERROR,
            "CGI location is null"
        );
    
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
    root_.clear();
    envVariables_.clear();

    request_ = NULL;
    location_ = NULL;
    cgiPid_ = fd::INVALID_FD;
    bodyWritten_ = 0;
    inputClosed_ = true;
    outputClosed_ = true;
    childExited_ = true;
    childStatus_ = 0;
    startedAt_ = 0;
}

// ============================== Run CGI script ==============================

/**
 * @brief Executes the CGI script based on 
 * the current configuration and request.
 * 
 * @throws  CGIError if there is an error during 
 *          the setup or execution process.
**/
void CGIHandler::run()
{
    startAsync();
}

/**
 * @brief   Builds the argument vector (argv)
 *          for execve based on the script extension.
 * 
 * @throws CGIError if the extension is not mapped to any executable.
 */
void CGIHandler::buildArgv()
{
    std::map<std::string, std::string>::
    const_iterator cgiExecutable = cgiExecutables_.find(scriptExtension_);

    if (cgiExecutable == cgiExecutables_.end())
    {
        throw CGIError(
            CGIError::INTERNAL_ERROR,
            HTTP_INTERNAL_SERVER_ERROR,
            "No executable found for the requested CGI script extension"
        );
    }

    const std::string& interpreterPath = cgiExecutable->second;

    argv_ = new char*[3];
    argv_[0] = strdup(interpreterPath.c_str());
    argv_[1] = strdup(scriptPath_.c_str());
    argv_[2] = NULL;

    if (!argv_[0] || !argv_[1])
    {
        throw CGIError(
            CGIError::INTERNAL_ERROR,
            HTTP_INTERNAL_SERVER_ERROR,
            "Memory allocation failed for CGI arguments"
        );
    }
}

/**
 * @brief Sets up the full path to the CGI script based on 
 * the root and script name.
**/
void CGIHandler::setupScriptPath()
{
    if (root_.empty())
        throw CGIError(
            CGIError::INVALID_LOCATION,
            HTTP_INTERNAL_SERVER_ERROR,
            "CGI root is empty"
        );

    if (scriptName_.empty())
        throw CGIError(
            CGIError::SCRIPT_NOT_FOUND,
            HTTP_NOT_FOUND,
            "CGI script name is empty"
        );
    
    scriptPath_ = joinPath(root_, scriptName_);

    if (scriptPath_.empty())
        throw CGIError(
            CGIError::INTERNAL_ERROR,
            HTTP_INTERNAL_SERVER_ERROR,
            "CGI script path could not be built"
        );
}

/**
 * @brief   Validates the CGI script path to ensure it exists,
 *          is a regular file, and is executable.
 *
 * @throws  CGIError if the script file is not found,
 *          is a directory, is not a regular file,
 *          or is not executable.
 */
void CGIHandler::validateScriptPath()
{
    struct stat st;

    if (stat(scriptPath_.c_str(), &st) == -1)
    {
        throw CGIError(
            CGIError::SCRIPT_NOT_FOUND,
            HTTP_NOT_FOUND,
            "CGI script file was not found"
        );
    }

    if (isDirectoryMode(st.st_mode))
    {
        throw CGIError(
            CGIError::SCRIPT_IS_DIRECTORY,
            HTTP_FORBIDDEN,
            "CGI script path points to a directory"
        );
    }

    if (!isRegularFileMode(st.st_mode))
    {
        throw CGIError(
            CGIError::SCRIPT_IS_NON_REGULAR,
            HTTP_FORBIDDEN,
            "CGI script path is not a regular file"
        );
    }

    if (!isExecutablePath(scriptPath_))
    {
        throw CGIError(
            CGIError::SCRIPT_NOT_EXECUTABLE,
            HTTP_FORBIDDEN,
            "CGI script is not executable"
        );
    }
}

/**
 * @brief Builds the environment variables for the CGI script execution.
**/
static char **buildEnvpFromMap(
    const std::map<std::string, std::string>& variables
)
{
    char **envp = new char*[variables.size() + 1];
    size_t index = 0;

    std::map<std::string, std::string>::const_iterator it = variables.begin();
    for (; it != variables.end(); ++it)
    {
        const std::string entry = it->first + "=" + it->second;
        envp[index] = strdup(entry.c_str());
        if (!envp[index])
        {
            envp[index] = NULL;
            freeArgv(envp);
            throw CGIError(
                CGIError::INTERNAL_ERROR,
                HTTP_INTERNAL_SERVER_ERROR,
                "Memory allocation failed for CGI environment"
            );
        }
        ++index;
    }

    envp[index] = NULL;
    return (envp);
}

/**
 * @brief Builds the CGI environment variables and envp array.
 *
 * @throws CGIError if memory allocation for envp entries fails.
 */
void CGIHandler::buildEnvVariables()
{

    if (!request_) return ;

    envVariables_[cgi::GATEWAY_INTERFACE_ENV] = cgi::CGI_VERSION_1_1;
    envVariables_[cgi::REQUEST_METHOD_ENV] = request_->getMethod();
    envVariables_[cgi::QUERY_STRING_ENV] = queryString_;
    envVariables_[cgi::PATH_INFO_ENV] = pathInfo_;
    envVariables_[cgi::SCRIPT_NAME_ENV] = scriptName_;
    envVariables_[cgi::SCRIPT_FILENAME_ENV] = scriptPath_;
    envVariables_[cgi::SERVER_PROTOCOL_ENV] = request_->getVersion();


    if (!cgiPass_.empty())
        envVariables_[cgi::CGI_PASS] = cgiPass_;

    if (!cookies_.empty())
        envVariables_[cgi::HTTP_COOKIE] = cookies_;

    addContentEnvVariables();
    addHeaderEnvVariables();

    freeArgv(envp_);
    envp_ = buildEnvpFromMap(envVariables_);
}

/**
 * @brief Parses the location configuration
 * and HTTP request to extract necessary
 * information for CGI execution.
 * 
 * @throws CGIError if the script name cannot be resolved from the request path.
 * @throws CGIError if the CGI script extension is not found in the request path.
 */
void CGIHandler::parseLocationAndRequest()
{
    if (!request_ || !location_)  return ;

    root_ = location_->getRoot().getValue();
    cookies_ = request_->getRawCookies();
    cgiPass_ = location_->getCgiPass().getValue();
    queryString_ = request_->getQueryString();

    if (!parsePathInfo())
         throw CGIError(
            CGIError::SCRIPT_NOT_FOUND,
            HTTP_NOT_FOUND,
            "CGI script extension was not found in request path"
        );

    if (scriptName_.empty())
        throw CGIError(
            CGIError::SCRIPT_NOT_FOUND,
            HTTP_NOT_FOUND,
            "CGI script could not be resolved from request path"
        );
}

// ============ Utils of buildEnvVariables() ============

/**
 * @brief   Adds content-related environment variables for
 *          the CGI script execution.
**/
void CGIHandler::addContentEnvVariables()
{
    std::string contentType;
    std::string contentLength;

    contentType = request_->getHeader(http::CONTENT_TYPE_HEADER);
    contentLength = request_->getHeader(http::CONTENT_LENGTH_HEADER);

    if (!contentType.empty())
        envVariables_[cgi::CONTENT_TYPE_ENV] = contentType;
    if (!contentLength.empty())
        envVariables_[cgi::CONTENT_LENGTH_ENV] = contentLength;
    else if (request_->hasBody())
        envVariables_[cgi::CONTENT_LENGTH_ENV] = toStr(request_->getBody().size());
}

/**
 * @brief Converts an HTTP header name to 
 *        the corresponding CGI environment variable name.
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
 * @brief   Adds header-related environment variables 
 *          for the CGI script execution.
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
        if (name == http::CONTENT_TYPE_HEADER
            || name == http::CONTENT_LENGTH_HEADER
            || name == http::COOKIES_HEADER
        )
            continue;

        envVariables_[toCgiHeaderName(name)] = value;
    }
}

// ============ Utils of parseLocationAndRequest() ============

/**
 * @brief   Parses the request path to extract 
 *          the CGI script name and path information.
 *
 * This method identifies the end of the script name
 * and the start of the script extension
 * within the request path,
 * allowing for proper handling of CGI script execution.
 * 
 * @return  true if the script name and path information
 *          are successfully parsed,
 *          false otherwise.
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
 * This method searches for the configured CGI extensions
 * in the request path and
 * determines the end position of the script name
 * and the start position of the script extension.
 * 
 * @param endPos Output parameter that will hold
 * the end position of the script name.
 * @param extensionStartPos Output parameter that will hold
 * the start position of the script extension.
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
    const char SLASH = '/';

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

/**
 * @brief Closes a file descriptor and resets it to INVALID_FD.
 *
 * @param fd File descriptor reference to close and reset.
 */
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

/**
 * @brief Sets the request used by this CGI handler.
 *
 * @param request Request pointer to store.
 */
void CGIHandler::setRequest(const http::Request* request)
{
    request_ = request;
}

/**
 * @brief Sets the location configuration used by this CGI handler.
 *
 * @param location Location pointer to store.
 */
void CGIHandler::setLocation(const cfg::Location* location)
{
    location_ = location;
}

/**
 * @brief Returns accumulated CGI standard output.
 *
 * @return CGI output buffer.
 */
const std::string &CGIHandler::getOutput() const
{
    return (output_);
}

/**
 * @brief Returns accumulated CGI standard error.
 *
 * @return CGI error output buffer.
 */
const std::string &CGIHandler::getErrorOutput() const
{
    return (errorOutput_);
}
