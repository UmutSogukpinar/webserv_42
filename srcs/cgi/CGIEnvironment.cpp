#include <cstring>
#include <unistd.h>
#include <sys/stat.h>

#include "../../includes/config/directives/Location.hpp"
#include "../../includes/cgi/CGIHandler.hpp"
#include "../../includes/cgi/CGIError.hpp"
#include "../../includes/constants/CgiConstants.hpp"
#include "../../includes/http/Request.hpp"
#include "../../includes/utils/utils.hpp"


// ========== Constructors & Destructor ==========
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
    envVariables_[cgi::REQUEST_URI_ENV] = pathInfo_;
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
static std::string toCgiHeaderName(const std::string& headerName)
{
    std::string result;
    result.reserve(5 + headerName.size());
    result = "HTTP_";

    for (std::string::size_type i = 0; i < headerName.size(); ++i)
    {
        const char c = headerName[i];

        if (c == '-')
            result += '_';
        else if (c >= 'a' && c <= 'z')
            result += static_cast<char>(c - 'a' + 'A');
        else
            result += c;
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
