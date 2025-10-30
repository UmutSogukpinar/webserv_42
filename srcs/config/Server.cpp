#include <iostream>
#include <fstream>
#include "Server.hpp"
#include "Location.hpp"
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

const std::string& cfg::Server::getRoot() const
{
    return (root_);
}

const std::vector<std::string>& cfg::Server::getIndexes() const
{
    return (indexes_);
}

std::size_t cfg::Server::getClientMaxBodySize() const
{
    return (clientMaxBodySize_);
}

const std::map<uint16_t, std::string>& cfg::Server::getErrorPages() const
{
    return (errorPages_);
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

void cfg::Server::setRoot(const std::string& root)
{
    if (root.empty())
        throw std::runtime_error("missing path in 'root' directive");

    // Check for invalid characters
    for (size_t i = 0; i < root.size(); ++i)
    {
        char c = root[i];
        if (c == ' ' || c == '"' || c == '\'' || c == ';' || c == '{' || c == '}')
        {
            std::ostringstream oss;
            oss << "invalid character '" << c << "' in 'root' directive";
            throw std::runtime_error(oss.str());
        }
    }

    root_ = root;
}

/**
 * @brief Set the index files for the server.
 * 
 * @param files (const std::vector<std::string>&): The list of index files.
 * 
 * @throws std::runtime_error on invalid index file names or duplicates.
 */
void cfg::Server::setIndexes(const std::vector<std::string>& files)
{
    if (files.empty())
        throw std::runtime_error("index directive requires at least one parameter");

    for (std::vector<std::string>::const_iterator it = files.begin();
         it != files.end(); ++it)
    {
        const std::string& file = *it;

        // Empty check
        if (file.empty())
            throw std::runtime_error("empty value in 'index' directive");

        // Invalid character check (space, quote, etc.)
        for (size_t i = 0; i < file.size(); ++i)
        {
            char c = file[i];
            if (c == ' ' || c == '"' || c == '\'' || c == ';' || c == '{' || c == '}')
            {
                std::ostringstream oss;
                oss << "invalid character '" << c << "' in 'index' directive";
                throw std::runtime_error(oss.str());
            }
        }

        // Duplicate prevention
        for (std::vector<std::string>::const_iterator dup = indexes_.begin();
             dup != indexes_.end(); ++dup)
        {
            if (*dup == file)
                throw std::runtime_error("duplicate entry '" + file + "' in 'index' directive");
        }

        indexes_.push_back(file);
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

void cfg::Server::addErrorPage(uint16_t code, const std::string& path)
{
    errorPages_[code] = path;
}

void cfg::Server::addLocation(const cfg::Location& location)
{
    locations_.push_back(location);
}

void cfg::Server::addDirective(const std::string& key, const std::vector<std::string>& values)
{
    directives_[key] = values;
}

// =========================== Debug ===========================

void cfg::Server::debugPrint() const
{
    g_accessLog << "Server {\n";

    g_accessLog << "  listen: ";
    for (std::vector<std::pair<std::string, uint16_t> >::const_iterator it = listen_.begin();
         it != listen_.end(); ++it)
    {
        g_accessLog << it->first << ":" << it->second << " ";
    }
    g_accessLog << "\n";

    g_accessLog << "  server_name: ";
    for (std::vector<std::string>::const_iterator it = serverNames_.begin();
         it != serverNames_.end(); ++it)
    {
        g_accessLog << *it << " ";
    }
    g_accessLog << "\n";

    g_accessLog << "  root: " << root_ << "\n";

    g_accessLog << "  index: ";
    for (std::vector<std::string>::const_iterator it = indexes_.begin();
         it != indexes_.end(); ++it)
    {
        g_accessLog << *it << " ";
    }
    g_accessLog << "\n";

    g_accessLog << "  error_pages: ";
    for (std::map<uint16_t, std::string>::const_iterator it = errorPages_.begin();
         it != errorPages_.end(); ++it)
    {
        g_accessLog << it->first << " -> " << it->second << " ";
    }
    g_accessLog << "\n";

    g_accessLog << "}\n";
}
