#include "../../../includes/server/context/Connection.hpp"
#include "../../../includes/config/directives/Location.hpp"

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

    if (!findCgiScriptEnd(request_.getPath())) return (false);

    return (true);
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
    static const char SLASH = '/';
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
