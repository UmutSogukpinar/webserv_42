#include "iostream"

#include "../includes/cfg/Server.hpp"
#include "../includes/cfg/Location.hpp"
#include "utils.hpp"

// ================== Constructors & Destructor ==================

/**
 * @brief Construct a new Server object with default values.
 *
 * @details
 * - Initializes listenPort_ with DEFAULT_PORT (80).
 * - Initializes serverName_ with DEFAULT_SERVER_NAME ("localhost").
 * - Logs creation to standard output.
 */
cfg::Server::Server() 
    : listenPort_(DEFAULT_PORT), serverName_(DEFAULT_SERVER_NAME)
{
    std::cout << "[Server] Created with default values (port=" 
              << listenPort_ << ", name=\"" << serverName_ << "\")" 
              << std::endl;
}

/**
 * @brief Destroy the Server object.
 *
 * @details
 * - Cleans up resources owned by Server (if any).
 * - Logs destruction to standard output.
 */
cfg::Server::~Server()
{
    std::cout << "[Server] Destroyed (name=\"" << serverName_ << "\")" 
              << std::endl;
}


// ========================== Getters ===========================

/**
* @brief Get the listen port of the server.
*
* @return (int) Listen port number.
*/
int cfg::Server::getListenPort() const 
{
    return (listenPort_);
}

/**
* @brief Get the server name.
*
* @return (const std::string &) Server name.
*/
const std::string& cfg::Server::getServerName() const
{
    return (serverName_);
}

/**
* @brief Get the list of locations.
*
* @return (const std::vector<Location> &): List of locations.
*/
const std::vector<Location>& cfg::Server::getLocations() const
{
    return (locations_);
}


// =========================== Methods ===========================

/**
 * @brief Add a directive (configuration key-value pair) to the server.
 *
 * @details
 * - Stores the directive in the directives_ map.
 * - If the key is "listen", updates the server listen port.
 * - If the key is "server_name", updates the server name.
 *
 * @param key Directive name (e.g., "listen", "server_name").
 * @param values Directive values (list of strings).
 *
 * @return void
 */
void cfg::Server::addDirective(const std::string& key,
                                const std::vector<std::string>& values)
{
    directives_[key] = values;

    if (key == "listen" && !values.empty()) 
        listenPort_ = ft_stoi(values[0]);  // ? potentioal exception
    else if (key == "server_name" && !values.empty())
        serverName_ = values[0];
}

/**
 * @brief Add a new location block to the server configuration.
 *
 * @details
 * - Appends the given Location object to the internal locations_ list.
 *
 * @param location Location object containing path and directives.
 *
 * @return void
 */
void cfg::Server::addLocation(const Location& location)
{
    locations_.push_back(location);
}

