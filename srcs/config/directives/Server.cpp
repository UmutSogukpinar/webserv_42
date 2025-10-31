#include <iostream>
#include <fstream>
#include "../../includes/cfg/directives/Server.hpp"
#include "../../includes/cfg/directives/Location.hpp"
#include "utils.hpp"

// ============ Extern global logs ===========
extern std::ofstream g_accessLog;

// ================== Constructors & Destructor ==================

cfg::Server::Server()
    : clientMaxBodySize_(0) {}

cfg::Server::~Server() {}

// ========================== Getters ===========================

const std::vector<std::pair<std::string, uint16_t> >& cfg::Server::getListen() const
{
    return (listen_);
}

const std::vector<std::string>& cfg::Server::getServerNames() const
{
    return (serverNames_);
}

const std::vector<cfg::Location>& cfg::Server::getLocations() const
{
    return (locations_);
}

std::size_t cfg::Server::getClientMaxBodySize() const
{
    return (clientMaxBodySize_);
}

// ========================== Setters ===========================

/**
 * @brief Set the server names for the server.
 * 
 * @param names (const std::vector<std::string>&): The list of server names.
 * 
 * @throws std::runtime_error on invalid names or duplicates.
 */
void cfg::Server::setServerNames(const std::vector<std::string>& names)
{
    for (std::vector<std::string>::const_iterator it = names.begin();
         it != names.end(); ++it)
    {
        const std::string& name = *it;

        // Empty check
        if (name.empty())
            throw std::runtime_error("empty name in 'server_name' directive");

        // Character validation
        for (size_t i = 0; i < name.size(); ++i)
        {
            char c = name[i];
            if (!std::isalnum(c) && c != '-' && c != '.' && c != '_')
            {
                std::ostringstream oss;
                oss << "invalid character '" << c
                    << "' in 'server_name' directive";
                throw std::runtime_error(oss.str());
            }
        }

        // Duplicate prevention
        for (std::vector<std::string>::const_iterator dup = serverNames_.begin();
             dup != serverNames_.end(); ++dup)
        {
            if (*dup == name)
                throw std::runtime_error("duplicate name '" +
                    name + "' in 'server_name' directive");
        }

        serverNames_.push_back(name);
    }
}

void cfg::Server::setClientMaxBodySize(std::size_t size)
{
    clientMaxBodySize_ = size;
}

// =========================== Adders ===========================

/**
 * @brief Add a listening address and port to the server.
 * 
 * @param ip (const std::string&): The IP address to listen on.
 * @param port (uint16_t): The port number to listen on.
 * 
 * @throws std::runtime_error on duplicate listen directives.
 */
void cfg::Server::addListen(const std::string& ip, uint16_t port)
{
    for (std::vector<std::pair<std::string, uint16_t> >::const_iterator it = listen_.begin();
         it != listen_.end(); ++it)
    {
        if (it->first == ip && it->second == port)
            throw std::runtime_error("duplicate 'listen' directive for " + ip + ":" + toStr(port));
    }
    listen_.push_back(std::make_pair(ip, port));
}

void cfg::Server::addLocation(const cfg::Location& location)
{
    locations_.push_back(location);
}

// =========================== Debug ===========================

void cfg::Server::debugPrint() const
{
    g_accessLog << "Server {\n";

    // ---- listen ----
    g_accessLog << "  listen: ";
    for (std::vector<std::pair<std::string, uint16_t> >::const_iterator it = listen_.begin();
         it != listen_.end(); ++it)
    {
        g_accessLog << it->first << ":" << it->second << " ";
    }
    g_accessLog << "\n";

    // ---- server_name ----
    g_accessLog << "  server_name: ";
    for (std::vector<std::string>::const_iterator it = serverNames_.begin();
         it != serverNames_.end(); ++it)
    {
        g_accessLog << *it << " ";
    }
    g_accessLog << "\n";

    // ---- root ----
    g_accessLog << "  root: " << root_ << "\n";

    // ---- index ----
    g_accessLog << "  index: ";
    for (std::vector<std::string>::const_iterator it = indexes_.begin();
         it != indexes_.end(); ++it)
    {
        g_accessLog << *it << " ";
    }
    g_accessLog << "\n";

    // ---- error_pages ----
    g_accessLog << "  error_pages: ";
    for (std::map<uint16_t, std::string>::const_iterator it = errorPages_.begin();
         it != errorPages_.end(); ++it)
    {
        g_accessLog << it->first << " -> " << it->second << " ";
    }
    g_accessLog << "\n";

    // ---- client_max_body_size ----
    g_accessLog << "  client_max_body_size: " << clientMaxBodySize_ << "\n";

    // ---- autoindex ----
    g_accessLog << "  autoindex: " << (autoIndex_ ? "on" : "off") << "\n";

    // ---- locations ----
    for (std::vector<cfg::Location>::const_iterator it = locations_.begin();
         it != locations_.end(); ++it)
    {
        const cfg::Location& loc = *it;
        g_accessLog << "  Location " << loc.getPath() << " {\n";

        g_accessLog << "    root: " << loc.getRoot() << "\n";
        g_accessLog << "    index: ";
        for (std::vector<std::string>::const_iterator i = loc.getIndexes().begin();
             i != loc.getIndexes().end(); ++i)
        {
            g_accessLog << *i << " ";
        }
        g_accessLog << "\n";

        g_accessLog << "    autoindex: " << (loc.isAutoIndex() ? "on" : "off") << "\n";

        g_accessLog << "    accepted_methods: ";
        for (std::vector<std::string>::const_iterator i = loc.getAcceptedMethods().begin();
             i != loc.getAcceptedMethods().end(); ++i)
        {
            g_accessLog << *i << " ";
        }
        g_accessLog << "\n";

        g_accessLog << "    cgi_script: " << loc.getCgiScript() << "\n";
        g_accessLog << "    cgi_pass: " << loc.getCgiPass() << "\n";
        g_accessLog << "    upload_path: " << loc.getUploadPath() << "\n";
        g_accessLog << "    upload_enabled: " << (loc.isUploadEnabled() ? "true" : "false") << "\n";

        if (loc.hasRedirect())
        {
            g_accessLog << "    redirect: "
                        << loc.getRedirectCode() << " -> "
                        << loc.getRedirectUrl() << "\n";
        }

        // Error pages (location-level)
        if (!loc.getErrorPages().empty())
        {
            g_accessLog << "    error_pages: ";
            for (std::map<uint16_t, std::string>::const_iterator ep = loc.getErrorPages().begin();
                 ep != loc.getErrorPages().end(); ++ep)
            {
                g_accessLog << ep->first << " -> " << ep->second << " ";
            }
            g_accessLog << "\n";
        }

        g_accessLog << "  }\n"; // end of Location
    }

    g_accessLog << "}\n"; // end of Server
}
