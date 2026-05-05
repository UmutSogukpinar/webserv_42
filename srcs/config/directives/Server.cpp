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

cfg::Server::Server(SourceLocation sourceLocation) 
: ACommonDirectives(),
clientMaxBodySize_(ConfigValue<size_t>(1 * SizeUnit::MB)),
srcLoc_(sourceLocation) 
{}

cfg::Server::~Server() {}

// ========== Getters ==========


const std::vector<ConfigValue<cfg::ListenDirective > >&
cfg::Server::getListen() const
{
    return (listens_);
}

std::vector<cfg::ListenDirective>
cfg::Server::getListenDirectives() const
{
    std::vector<cfg::ListenDirective> result;
    result.reserve(listens_.size());

    for (size_t i = 0; i < listens_.size(); ++i)
        result.push_back(listens_[i].getValue());

    return (result);
}

std::vector<std::string> cfg::Server::getServerNames() const
{
    std::vector<std::string> names;
    names.reserve(serverNames_.size());

    std::vector<ConfigValue<std::string> >::
    const_iterator serverName = serverNames_.begin();

    for (; serverName != serverNames_.end(); ++serverName) 
        names.push_back(serverName->getValue());

    return (names);
}

const std::vector<cfg::Location>& cfg::Server::getLocations() const
{
    return (locations_);
}

const ConfigValue<std::size_t> &cfg::Server::getClientMaxBodySize() const
{
    return (clientMaxBodySize_);
}

const SourceLocation & cfg::Server::getSrcLoc() const
{
    return (srcLoc_);
}

// ========== Adders / Setters ==========

// Forward Declarations

static void checkDuplicateDefaultServer(
    const cfg::ListenDirective& existing,
    const cfg::ListenDirective& incoming
);

static void checkDuplicateListenDirective(
    const cfg::ListenDirective& existing,
    const cfg::ListenDirective& incoming
);

/**
 * @brief Adds a listen directive to the server configuration.
 *
 * The following validations are performed:
 * - Prevents multiple `default_server` directives bound to the same IP
 *   address and port within the same server.
 * - Prevents duplicate listen directives that bind to the same address
 *   with identical flags.
 *
 * @param entry 
 * (ConfigValue<cfg::ListenDirective>): The listen directive to be added.
 *
 * @throws std::runtime_error If a duplicate or invalid listen directive
 *         is detected for this server.
 */
#include "iostream"
void cfg::Server::addListen(const ConfigValue<cfg::ListenDirective>& entry)
{
    const cfg::ListenDirective& incoming = entry.getValue();
    std::vector<ConfigValue<cfg::ListenDirective> >::
    const_iterator listen = listens_.begin();

    for (; listen != listens_.end(); ++listen)
    {
        const cfg::ListenDirective& existing = listen->getValue();
        if (existing == incoming)
        {
            checkDuplicateDefaultServer(existing, incoming);
            checkDuplicateListenDirective(existing, incoming);
        }
    }

    listens_.push_back(entry);
}

/**
 * @brief Adds a server name to the server configuration.
 *
 * @param name (std::string): The server name to add, including its source location.
 */
void cfg::Server::addServerName(const ConfigValue<std::string>& name)
{
    serverNames_.push_back(name);
}


void cfg::Server::setClientMaxBodySize(const ConfigValue<std::size_t>& size)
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

// ========== Setting defaults ==========

void cfg::Server::setDefaults()
{
    setDefaultIndexes();
    setDefaultLocations();
    setDefaultListens();

    std::vector<cfg::Location>::iterator locIt = locations_.begin();
    for (; locIt != locations_.end(); ++locIt)
        locIt->setDefaults();
}

// ========== Cascade ==========

/**
 * @brief Propagates server-level configuration values to all locations.
 *
 * Iterates over each location block owned by this server and applies
 * inherited server configuration values through Location::cascade().
 */
void cfg::Server::cascade()
{
    std::vector<cfg::Location>::iterator location = locations_.begin();

	for (; location != locations_.end(); ++location)
		location->cascade(*this);
}

// ========== Validatiton ==========

/**
 * @brief Validates the server block configuration.
 *
 * Ensures that the server block has at least one listen directive, validates
 * every listen directive, and then validates each location block belonging
 * to the server.
 *
 * @throws configServerError If the server block has no listen directive.
 * @throws configServerError If any listen directive or location block is invalid.
 */
void cfg::Server::validate() const
{
    if (listens_.empty())
        throw configServerError("server block has no listen directive", srcLoc_);

    std::vector<ConfigValue<cfg::ListenDirective> >::const_iterator listen = listens_.begin();
    for (; listen != listens_.end(); ++listen)
        listen->getValue().validate();

    std::vector<cfg::Location>::const_iterator loc = locations_.begin();
    for (; loc != locations_.end(); ++loc) loc->validate(loc->getSrcLoc());
}

// =========== Utils of addListen() ===========

/**
 * @brief Checks whether two listen directives both declare default_server
 *        on the same address and port.
 *
 * @param existing Already registered listen directive.
 * @param incoming New listen directive to validate.
 *
 * @throw std::runtime_error If both directives are marked as default_server
 *        for the same IP and port.
 */
static void checkDuplicateDefaultServer(
    const cfg::ListenDirective& existing,
    const cfg::ListenDirective& incoming
)
{
    if (existing.isDefault() && incoming.isDefault())
    {
        std::string addr = incoming.getIp() + ":" + toStr(incoming.getPort());
        throw std::runtime_error("duplicate default server for " + addr);
    }
}

/**
 * @brief Checks whether two listen directives are exact duplicates
 *        (same IP, port, and default_server flag).
 *
 * @param existing Already registered listen directive.
 * @param incoming New listen directive to validate.
 *
 * @throw std::runtime_error If both directives have identical configuration
 *        (both default or both non-default) on the same address.
 */
static void checkDuplicateListenDirective(
    const cfg::ListenDirective& existing,
    const cfg::ListenDirective& incoming
)
{
    if (existing.isDefault() == incoming.isDefault())
    {
        std::string addr = incoming.getIp() + ":" + toStr(incoming.getPort());
        throw std::runtime_error("duplicate listen directive for " + addr);
    }
}

// =========== Utils of setDefaults() ===========

void cfg::Server::setDefaultIndexes()
{
    if (!indexes_.empty()) return ;

    const std::string DEFAULT_INDEX = "index.html";

    indexes_.push_back(ConfigValue<std::string>(DEFAULT_INDEX));
}

void cfg::Server::setDefaultLocations()
{
    if (!locations_.empty()) return ;

    const std::string DEFAULT_ROOT = "/";

    locations_.push_back(
        Location(
            ConfigValue<std::string>(DEFAULT_ROOT, SourceLocation()),
            SourceLocation()
        )
    );
}

void cfg::Server::setDefaultListens()
{
    if (!listens_.empty()) return ;

    const std::string DEFAULT_IP = "0.0.0.0";
    const int DEFAULT_PORT = 8080;

    listens_.push_back(
        ConfigValue<ListenDirective>(
            ListenDirective(DEFAULT_IP, DEFAULT_PORT, false)
        )
    );
}

// ===== Debug =====

void cfg::Server::debugPrint() const
{
    g_accessLog << "Server {\n";

    g_accessLog << "  listen: ";
    if (listens_.empty())
    {
        g_accessLog << "<empty>";
    }
    else
    {
        for (size_t i = 0; i < listens_.size(); ++i)
        {
            const cfg::ListenDirective &listen =
                listens_[i].getValue();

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
