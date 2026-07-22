#include "server/context/connection/Connection.hpp"
#include "../../includes/config/directives/Location.hpp"
#include "../../includes/utils/utils.hpp"

/**
 * @brief Checks whether the current request
 * should be handled as a CGI request.
 *
 * @return true if the request matches the CGI handling rules, 
 * false otherwise.
 */
bool Connection::isCgiRequest() const
{
    if (!location_) return (false);
    if (!location_->doesHaveCgi()) return (false);

    const std::string &path = request_.getPath();

    if (!findCgiScriptEnd(path) && !findExecutableCgi(path)) return (false);

    return (true);
}

/**
 * @brief Finds an executable CGI script without relying on an extension.
 *
 * The longest URI prefix that maps to an executable regular file is used so
 * that the remaining suffix can later be exposed as PATH_INFO.
 */
bool Connection::findExecutableCgi(const std::string &path) const
{
    if (path.empty()) return (false);

    std::size_t endPos = path.length();
    while (endPos > 0)
    {
        const std::string scriptName = path.substr(0, endPos);
        const std::string scriptPath = joinPath(
            location_->getRoot().getValue(),
            scriptName
        );

        if (isRegularFile(scriptPath) && isExecutablePath(scriptPath))
            return (true);

        const std::size_t slashPos = path.rfind('/', endPos - 1);
        if (slashPos == std::string::npos || slashPos == 0) break ;
        endPos = slashPos;
    }

    return (false);
}

// ====================== utils of isCgiRequest() ======================

/**
 * @brief Checks whether the request path contains a valid CGI script extension.
 *
 * @param path The request path to inspect.
 *
 * @return true if a valid CGI script extension is found, false otherwise.
 */
bool Connection::findCgiScriptEnd(const std::string &path) const
{
    const char SLASH = '/';
    const std::vector<ConfigValue<std::string> > &extensions =
        location_->getCgiExtensions();

    if (path.empty()) return (false);

    std::vector<ConfigValue<std::string> >::const_iterator
    cfgValue = extensions.begin();
    for (; cfgValue != extensions.end(); ++cfgValue)
    {
        const std::string &extension = cfgValue->getValue();

        if (extension.empty()) continue;

        std::size_t pos = path.find(extension);
        while (pos != std::string::npos)
        {
            std::size_t nextPos = pos + extension.length();

            if (nextPos == path.length() || path[nextPos] == SLASH)
                return (true);
            
            pos = path.find(extension, pos + 1);
        }
    }

    return (false);
}
