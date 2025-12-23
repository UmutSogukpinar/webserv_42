#include <sstream>
#include <fstream>

#include "../../../includes/config/directives/Server.hpp"
#include "utils.hpp"


// Global Variables
extern std::ofstream g_accessLog;

// ===== Constructors / Destructor =====

cfg::Server::Server()
{}

cfg::Server::~Server()
{}

// ===== Getters =====

const std::vector<ConfigValue<std::pair<std::string, uint16_t> > >&
cfg::Server::getListen() const
{
    return (listen_);
}


const std::vector<ConfigValue<std::string> >&
cfg::Server::getServerNames() const
{
    return (serverNames_);
}


const std::vector<cfg::Location>&
cfg::Server::getLocations() const
{
    return (locations_);
}


const ConfigValue<std::size_t>&
cfg::Server::getClientMaxBodySize() const
{
    return (clientMaxBodySize_);
}


// ===== Adders / Setters =====

void cfg::Server::addListen(
    const ConfigValue<std::pair<std::string, uint16_t> >& entry)
{
    // duplicate check
    for (size_t i = 0; i < listen_.size(); ++i)
    {
        if (listen_[i].getValue() == entry.getValue())
        {
            std::ostringstream oss;
            oss << "duplicate listen directive "
                << entry.getValue().first << ":"
                << entry.getValue().second;
            throw std::runtime_error(oss.str());
        }
    }

    listen_.push_back(entry);
}


/**
 * @brief Checks whether a server name already exists in the server configuration.
 *
 * @param names (string): The list of existing server names.
 * @param name (ConfigValue<string>): The server name to check for duplication.
 *
 * @return true if the server name already exists, false otherwise.
 */
static bool isDuplicateServerName(
    const std::vector<ConfigValue<std::string> >& names,
    const ConfigValue<std::string>& name)
{
    for (size_t i = 0; i < names.size(); ++i)
    {
        if (names[i].getValue() == name.getValue())
            return (true);
    }

    return (false);
}


/**
 * @brief Adds a server name to the server configuration.
 *
 * @param name (string): The server name to add, including its source location.
 *
 * @throws std::runtime_error If the server name is already defined.
 */
void cfg::Server::addServerName(
    const ConfigValue<std::string>& name)
{
    for (size_t i = 0; i < serverNames_.size(); ++i)
    {
        if (serverNames_[i].getValue() == name.getValue())
        {
            std::ostringstream oss;
            oss << "duplicate server_name "
                << quote(name.getValue());
            throw std::runtime_error(oss.str());
        }
    }

    serverNames_.push_back(name);
}


void cfg::Server::setClientMaxBodySize(
    const ConfigValue<std::size_t>& size)
{
    clientMaxBodySize_ = size;
}


void cfg::Server::addLocation(const cfg::Location& location)
{
    locations_.push_back(location);
}

// ===== Debug =====

void cfg::Server::debugPrint() const
{
    g_accessLog << "Server {\n";

    g_accessLog << "  listen: ";
    for (size_t i = 0; i < listen_.size(); ++i)
    {
        g_accessLog << listen_[i].getValue().first
                    << ":" << listen_[i].getValue().second << " ";
    }
    g_accessLog << "\n";

    g_accessLog << "  server_name: ";
    for (size_t i = 0; i < serverNames_.size(); ++i)
        g_accessLog << serverNames_[i].getValue() << " ";
    g_accessLog << "\n";

    g_accessLog << "  root: " << root_.getValue() << "\n";

    g_accessLog << "  index: ";
    for (size_t i = 0; i < indexes_.size(); ++i)
        g_accessLog << indexes_[i].getValue() << " ";
    g_accessLog << "\n";

    g_accessLog << "  client_max_body_size: "
                << clientMaxBodySize_.getValue() << "\n";

    g_accessLog << "  autoindex: "
                << (autoIndex_.getValue() ? "on" : "off") << "\n";

    for (size_t i = 0; i < locations_.size(); ++i)
        locations_[i].debugPrint();

    g_accessLog << "}\n";
}
