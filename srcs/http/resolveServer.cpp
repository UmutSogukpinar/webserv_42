// ===== Custom includes =====
#include "../../includes/server/context/ASocketContext.hpp"
#include "../../includes/server/Server.hpp"
#include "../../includes/config/directives/Server.hpp"

// ==== forward declaration ====
static std::string stripPortFromHost(const std::string& host);

void Connection::resolveServer()
{
    if (!validateHostHeader()) return ;

    cfg::Server* matchedServer = resolveMatchedServer();

    if (!setResolvedServer(matchedServer)) return ;

    if (request_.hasBody())  state_ = READING_BODY;
    else state_ = PROCESSING;
}

bool Connection::validateHostHeader()
{
    const std::string hostHeader = request_.getHeader(http::HOST_HEADER);

    if (request_.getVersion() == http::HTTP_VERSION_1_1 && 
        hostHeader.empty())
    {
        status_ = HTTP_BAD_REQUEST;
        keepAlive_ = false;
        shouldClose_ = true;
        state_ = WRITING;
        return (false);
    }
    return (true);
}

cfg::Server* Connection::resolveMatchedServer() const
{
    const std::string hostHeader = request_.getHeader(http::HOST_HEADER);
    const std::string hostName = toLower(stripPortFromHost(hostHeader));

    cfg::Server* matchedServer = findServerByHost(hostName);

    if (matchedServer == NULL) 
        matchedServer = listener_->getDefaultServer();

    return (matchedServer);
}

bool Connection::setResolvedServer(cfg::Server* matchedServer)
{
    if (matchedServer == NULL)
    {
        status_ = HTTP_INTERNAL_SERVER_ERROR;
        keepAlive_ = false;
        shouldClose_ = true;
        state_ = WRITING;
        return (false);
    }

    server_ = matchedServer;
    resolveLocation();
    return (true);
}

static std::string stripPortFromHost(const std::string& host)
{
    const char COLUMN_SEP = ':';
    size_t pos = host.find(COLUMN_SEP);

    if (pos == std::string::npos) return (host);

    return (host.substr(0, pos));
}

cfg::Server* Connection::findServerByHost(const std::string& host) const
{
    const std::vector<cfg::Server *> servers =  listener_->getServers();

    std::vector<cfg::Server *>::const_iterator serverIt = servers.begin();
    for (; serverIt != servers.end(); ++serverIt)
    {
        const cfg::Server& server = **serverIt;
        const std::vector<std::string>& serverNames = server.getServerNames();

        std::vector<std::string>::const_iterator nameIt = serverNames.begin();
        for (; nameIt != serverNames.end(); ++nameIt)
        {
            const std::string& serverName = *nameIt;

            if (toLower(serverName) == host)
                return (const_cast<cfg::Server*>(&server));
        }
    }

    return (NULL);
}

void Connection::resolveLocation()
{
    const std::string& requestPath = request_.getPath();
    const std::vector<cfg::Location>& locations = server_->getLocations();

    const cfg::Location* bestMatch = NULL;
    size_t bestMatchLength = 0;

    std::vector<cfg::Location>::const_iterator it = locations.begin();
    for (; it != locations.end(); ++it)
    {
        const cfg::Location& location = *it;
        const std::string& locationPath = location.getPath().getValue();

        if (!isLocationPrefixMatch(requestPath, locationPath)) continue;

        if (locationPath.length() > bestMatchLength)
        {
            bestMatch = &location;
            bestMatchLength = locationPath.length();
        }
    }

    location_ = bestMatch;
}

bool Connection::isLocationPrefixMatch(
    const std::string& requestPath,
    const std::string& locationPath
) const
{
    static const char PATH_SEPARATOR = '/';

    if (locationPath.empty()) return (false);

    if (requestPath.compare(0, locationPath.length(), locationPath) != 0)
        return (false);

    if (requestPath.length() == locationPath.length()) return (true);

    const bool locationEndsWithSlash =
        locationPath[locationPath.length() - 1] == PATH_SEPARATOR;

    if (locationEndsWithSlash) return (true);

    return (requestPath[locationPath.length()] == PATH_SEPARATOR);
}
