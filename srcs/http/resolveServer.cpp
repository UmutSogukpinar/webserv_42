// ===== Custom includes =====
#include "../../includes/server/context/ASocketContext.hpp"
#include "../../includes/server/Server.hpp"
#include "../../includes/config/directives/Server.hpp"

// ==== forward declaration ====
static std::string stripPortFromHost(const std::string& host);

/**
 * @brief Resolves the target server and next connection state.
 *
 * Validates the Host header, finds the matching virtual server, assigns it
 * to the connection, resolves the matching location, and then moves the
 * connection either to body reading or request processing.
 */
void Connection::resolveServer()
{

    const cfg::Server* matchedServer = resolveMatchedServer();

    if (!setResolvedServer(matchedServer)) return ;

    if (request_.hasBody()) state_ = READING_BODY;
    else state_ = PROCESSING;
}

/**
 * @brief Resolves the best matching server for the current request.
 *
 * Uses the Host header to find a matching server_name among the listener's
 * servers. If no server matches the host, the listener's default server is
 * returned.
 *
 * @return Pointer to the matched server, or the listener default server if
 * no host match is found.
 */
const cfg::Server* Connection::resolveMatchedServer() const
{
    const std::string hostHeader = request_.getHeader(http::HOST_HEADER);
    const std::string hostName = toLower(stripPortFromHost(hostHeader));

    const cfg::Server* matchedServer = findServerByHost(hostName);

    if (matchedServer == NULL) 
        matchedServer = listener_->getDefaultServer();

    return (matchedServer);
}

/**
 * @brief Stores the resolved server and resolves the request location.
 *
 * If no server could be resolved, the connection is marked with an internal
 * server error. Otherwise, the server is stored and the best matching
 * location is resolved.
 *
 * @param matchedServer Server selected for the current request.
 *
 * @return true if the server was successfully assigned, false otherwise.
 */
bool Connection::setResolvedServer(const cfg::Server* matchedServer)
{
    if (matchedServer == NULL)
    {
        setError(HTTP_INTERNAL_SERVER_ERROR);
        return (false);
    }

    server_ = matchedServer;
    resolveLocation();
    return (true);
}

/**
 * @brief Removes the port part from a Host header value.
 *
 * Splits the given host value at the first colon and returns the part before
 * it. If the value does not contain a colon, it is returned unchanged.
 *
 * @param host Raw Host header value.
 *
 * @return Hostname without the port part.
 */
static std::string stripPortFromHost(const std::string& host)
{
    const char COLUMN_SEP = ':';
    size_t pos = host.find(COLUMN_SEP);

    if (pos == std::string::npos) return (host);

    return (host.substr(0, pos));
}

/**
 * @brief Finds a configured server by its server_name value.
 *
 * Iterates over all servers attached to the listener and compares the given
 * host against each configured server_name using a case-insensitive match.
 *
 * @param host Lowercase hostname extracted from the Host header.
 *
 * @return Pointer to the matching server, or NULL if no server matches.
 */
const cfg::Server* Connection::findServerByHost(const std::string& host) const
{
    const std::vector<const cfg::Server *>& servers = listener_->getServers();

    std::vector<const cfg::Server *>::const_iterator serverIt = servers.begin();
    for (; serverIt != servers.end(); ++serverIt)
    {
        const cfg::Server& server = **serverIt;
        const std::vector<std::string>& serverNames = server.getServerNames();

        std::vector<std::string>::const_iterator nameIt = serverNames.begin();
        for (; nameIt != serverNames.end(); ++nameIt)
        {
            const std::string& serverName = *nameIt;

            if (toLower(serverName) == host)
                return (&server);
        }
    }

    return (NULL);
}

/**
 * @brief Resolves the best matching location for the current request path.
 *
 * Uses longest-prefix matching against the server's configured locations.
 * The location with the longest valid prefix match is selected and stored
 * in the connection.
 */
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

/**
 * @brief Checks whether a location path matches a request path by prefix.
 *
 * A match is valid when the request path starts with the location path and
 * the match ends on a path boundary. This prevents "/images" from matching
 * paths such as "/images-old" while still allowing "/images/file.png".
 *
 * @param requestPath Path from the HTTP request target.
 * @param locationPath Configured location path.
 *
 * @return true if the location path is a valid prefix match, false otherwise.
 */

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
