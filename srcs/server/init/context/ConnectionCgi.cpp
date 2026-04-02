#include "../../../includes/server/context/Connection.hpp"
#include "../../../includes/config/directives/Location.hpp"

bool Connection::isCgiRequest() const
{
    std::string::size_type scriptEnd;

    if (!location_) return (false);
    if (!location_->doesHaveCgi()) return (false);

    if (!findCgiScriptEnd(request_.getPath(), scriptEnd)) return (false);

    return (true);
}

// ====================== utils of isCgiRequest() ======================

bool Connection::findCgiScriptEnd(
    const std::string &path,
    std::string::size_type &endPos
) const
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
            {
                endPos = nextPos;
                return (true);
            }
            pos = path.find(extension, pos + 1);
        }
    }

    return (false);
}
