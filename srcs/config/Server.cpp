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

void cfg::Server::setServerNames(const std::vector<std::string>& names)
{
    serverNames_ = names;
}

void cfg::Server::setRoot(const std::string& root)
{
    root_ = root;
}

void cfg::Server::setIndexes(const std::vector<std::string>& files)
{
    indexes_ = files;
}

void cfg::Server::setClientMaxBodySize(std::size_t size)
{
    clientMaxBodySize_ = size;
}

// =========================== Adders ===========================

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
