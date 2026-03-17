// ===== Standard includes =====
#include <sstream>
#include <fstream>

// ===== Custom includes =====
#include "../../../includes/config/directives/Server.hpp"
#include "../../../includes/config/exceptions/ConfigServerError.hpp"
#include "../../../includes/utils/utils.hpp"

// Global Variables
extern std::ofstream g_accessLog;

// ========== Constructors / Destructor ==========

cfg::Server::Server(SourceLocation sourceLocation) : srcLoc_(sourceLocation) {}

cfg::Server::~Server() {}

// ========== Getters ==========

const std::vector<ConfigValue<cfg::ListenDirective > >&
cfg::Server::getListen() const
{
    return (listen_);
}

std::vector<cfg::ListenDirective>
cfg::Server::getListenDirectives() const
{
    std::vector<cfg::ListenDirective> result;
    result.reserve(listen_.size());

    for (size_t i = 0; i < listen_.size(); ++i)
        result.push_back(listen_[i].getValue());

    return (result);
}


std::vector<std::string> cfg::Server::getServerNames() const
{
    std::vector<std::string> names;
    names.reserve(serverNames_.size());

    std::vector<ConfigValue<std::string> >::const_iterator it = serverNames_.begin();
    for (; it != serverNames_.end(); ++it) names.push_back(it->getValue());

    return (names);
}

const std::vector<cfg::Location> &
cfg::Server::getLocations() const
{
    return (locations_);
}

const ConfigValue<std::size_t> &
cfg::Server::getClientMaxBodySize() const
{
    return (clientMaxBodySize_);
}

const SourceLocation & cfg::Server::getSrcLoc() const
{
    return (srcLoc_);
}


// ========== Adders / Setters ==========

// TODO: Check later
/**
 * @brief Adds a listen directive to the server configuration.
 *
 * This function inserts a new listen directive into the server while
 * enforcing server-level invariants defined by nginx semantics.
 *
 * The following validations are performed:
 * - Prevents multiple `default_server` directives bound to the same IP
 *   address and port within the same server.
 * - Prevents duplicate listen directives that bind to the same address
 *   with identical flags.
 *
 * @param entry (ConfigValue<cfg::ListenDirective>): The listen directive to be added.
 *
 * @throws std::runtime_error If a duplicate or invalid listen directive
 *         is detected for this server.
 */
void cfg::Server::addListen(
    const ConfigValue<cfg::ListenDirective>& entry)
{
    const cfg::ListenDirective& incoming = entry.getValue();

    for (size_t i = 0; i < listen_.size(); ++i)
    {
        const cfg::ListenDirective& existing =
            listen_[i].getValue();

        // Same IP + port
        if (existing == incoming)
        {
            // Two default servers on the same address is invalid
            if (existing.isDefault() && incoming.isDefault())
            {
                throw std::runtime_error(
                    "duplicate default server for "
                    + incoming.getIp() + ":"
                    + toStr(incoming.getPort())
                );
            }

            // Exact duplicate listen directive
            if (existing.isDefault() == incoming.isDefault())
            {
                throw std::runtime_error(
                    "duplicate listen directive for "
                    + incoming.getIp() + ":"
                    + toStr(incoming.getPort())
                );
            }
        }
    }

    listen_.push_back(entry);
}

/**
 * @brief Adds a server name to the server configuration.
 *
 * @param name (std::string): The server name to add, including its source location.
 */
void cfg::Server::addServerName(
    const ConfigValue<std::string>& name)
{
    serverNames_.push_back(name);
}


void cfg::Server::setClientMaxBodySize(
    const ConfigValue<std::size_t>& size)
{
    clientMaxBodySize_ = size;
}

void cfg::Server::addLocation(const cfg::Location& location)
{
    std::vector<cfg::Location>::const_iterator it = locations_.begin();
    for (; it != locations_.end(); ++it)
    {
        if (*it == location)
            throw configServerError(
                "duplicate location path in server block",
                location.getSrcLoc()
            );
    }

    locations_.push_back(location);
}

// ========== Validatiton ==========

void cfg::Server::validate() const
{
    if (listen_.empty())
        throw configServerError("server block has no listen directive", srcLoc_);

    // Validate listen directives
    std::vector<ConfigValue<cfg::ListenDirective> >::const_iterator listen = listen_.begin();
    for (; listen != listen_.end(); ++listen) listen->getValue().validate();

    // Reject duplicate listen addresses inside the same server block
    std::vector<ConfigValue<cfg::ListenDirective> >::const_iterator a = listen_.begin();
    for (; a != listen_.end(); ++a)
    {
        std::vector<ConfigValue<cfg::ListenDirective> >::const_iterator b = a;
        ++b;

        for (; b != listen_.end(); ++b)
        {
            if (a == b)
                throw configServerError(
                    "duplicate listen address in server block", 
                    a->getLocation()
                );
        }
    }

    // Validate locations if any
    std::vector<cfg::Location>::const_iterator loc = locations_.begin();
    for (; loc != locations_.end(); ++loc) loc->validate(loc->getSrcLoc());
    
}

// ========== Resolution ==========

void cfg::Server::resolveDirectives()
{
    std::vector<cfg::Location>::iterator location;
	for (location = locations_.begin(); location != locations_.end(); ++location)
		location->resolveDirectives(*this);
}

// ===== Debug =====

void cfg::Server::debugPrint() const
{
    g_accessLog << "Server {\n";

    g_accessLog << "  listen: ";
    if (listen_.empty())
    {
        g_accessLog << "<empty>";
    }
    else
    {
        for (size_t i = 0; i < listen_.size(); ++i)
        {
            const cfg::ListenDirective &listen =
                listen_[i].getValue();

            g_accessLog << listen.getIp()
                        << ":" << listen.getPort();

            if (listen.isDefault())
                g_accessLog << " (default)";

            g_accessLog << " ";
        }
    }
    g_accessLog << "\n";

    g_accessLog << "  server_name: ";
    if (serverNames_.empty())
        g_accessLog << "<empty>";
    else
        for (size_t i = 0; i < serverNames_.size(); ++i)
            g_accessLog << serverNames_[i].getValue() << " ";
    g_accessLog << "\n";

    g_accessLog << "  root: "
                << (root_.getValue().empty()
                        ? "<empty>"
                        : root_.getValue())
                << "\n";

    g_accessLog << "  index: ";
    if (indexes_.empty())
        g_accessLog << "<empty>";
    else
        for (size_t i = 0; i < indexes_.size(); ++i)
            g_accessLog << indexes_[i].getValue() << " ";
    g_accessLog << "\n";

    g_accessLog << "  client_max_body_size: "
                << clientMaxBodySize_.getValue()
                << "\n";

    g_accessLog << "  autoindex: "
                << (autoIndex_.getValue() ? "on" : "off")
                << "\n";

    if (locations_.empty())
    {
        g_accessLog << "  locations: ";
        g_accessLog << "<empty>\n";
    }
    else
    {
        g_accessLog << "\n";
        for (size_t i = 0; i < locations_.size(); ++i)
            locations_[i].debugPrint();
    }

    g_accessLog << "}\n";
}
