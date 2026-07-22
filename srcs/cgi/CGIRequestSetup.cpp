#include <cstring>
#include <iostream>
#include <unistd.h>
#include <sys/stat.h>

#include "../../includes/config/directives/Location.hpp"
#include "../../includes/cgi/CGIHandler.hpp"
#include "../../includes/cgi/CGIError.hpp"
#include "../../includes/constants/CgiConstants.hpp"
#include "../../includes/http/Request.hpp"
#include "../../includes/utils/utils.hpp"


/**
 * @brief Builds argv for the configured CGI interpreter and script.
 *
 * Falls back to direct script execution when the extension has no configured
 * or built-in interpreter. In that case the executable script's shebang is
 * responsible for selecting the interpreter.
 */
void CGIHandler::buildArgv()
{
    std::string interpreterPath = cgiPass_;
    bool executeScriptDirectly = false;

    if (interpreterPath.empty())
    {
        std::map<std::string, std::string>::const_iterator cgiExecutable =
            cgiExecutables_.find(scriptExtension_);

        if (cgiExecutable == cgiExecutables_.end())
        {
            std::cerr << YELLOW << WARNING << RESET << SPACE
                      << "No CGI interpreter configured for extension "
                      << scriptExtension_
                      << "; executing script directly" << std::endl;
            g_accessLog << WARNING << SPACE
                        << "No CGI interpreter configured for extension "
                        << scriptExtension_
                        << "; executing script directly" << std::endl;
            executeScriptDirectly = true;
        }
        else
            interpreterPath = cgiExecutable->second;
    }

    if (executeScriptDirectly)
    {
        argv_ = new char*[2];
        argv_[0] = strdup(scriptPath_.c_str());
        argv_[1] = NULL;
    }
    else
    {
        argv_ = new char*[3];
        argv_[0] = strdup(interpreterPath.c_str());
        argv_[1] = strdup(scriptPath_.c_str());
        argv_[2] = NULL;
    }

    if (!argv_[0] || (!executeScriptDirectly && !argv_[1]))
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
 * @brief Extracts CGI configuration and request path metadata.
 */
void CGIHandler::parseLocationAndRequest()
{
    if (!request_ || !location_)  return ;

    root_ = location_->getRoot().getValue();
    cookies_ = request_->getRawCookies();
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

    if (location_->getCgiPassExtension().getValue() == scriptExtension_)
        cgiPass_ = location_->getCgiPass().getValue();
}

/**
 * @brief Parses script name, extension, and PATH_INFO from the request URI.
 */
bool CGIHandler::parsePathInfo()
{
    const std::string &requestPath = request_->getPath();
    std::size_t endPos;
    std::size_t extensionStartPos;

    if (requestPath.empty()) return (false);
    if (!findScriptEnd(endPos, extensionStartPos))
    {
        if (!findExecutableScriptEnd(endPos)) return (false);
        extensionStartPos = endPos;
    }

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
 * @brief Resolves an extensionless, directly executable CGI script.
 *
 * Checks URI components from longest to shortest. This preserves PATH_INFO
 * support while ensuring only a regular executable file is selected.
 */
bool CGIHandler::findExecutableScriptEnd(std::size_t &endPos) const
{
    const std::string &requestPath = request_->getPath();

    endPos = requestPath.length();
    while (endPos > 0)
    {
        const std::string candidate = joinPath(
            root_,
            requestPath.substr(0, endPos)
        );

        if (isRegularFile(candidate) && isExecutablePath(candidate))
            return (true);

        const std::size_t slashPos = requestPath.rfind('/', endPos - 1);
        if (slashPos == std::string::npos || slashPos == 0) break ;
        endPos = slashPos;
    }

    return (false);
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
    const std::vector<ConfigValue<std::string> >& extensions =
        location_->getCgiExtensions();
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
