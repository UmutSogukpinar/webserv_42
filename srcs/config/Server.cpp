#include "iostream"

#include "../includes/cfg/Server.hpp"
#include "../includes/cfg/Location.hpp"
#include "utils.hpp"

// ================== Constructors & Destructor ==================

// Default constructor
cfg::Server::Server() {}

// Destructor
cfg::Server::~Server() {}


// ========================== Getters ===========================


const std::vector<std::pair<std::string, uint16_t> >& cfg::Server::getListen() const
{
    return (listen_);
}

const std::string& cfg::Server::getServerName() const
{
    return (serverName_);
}

const std::vector<cfg::Location>& cfg::Server::getLocations() const
{
    return (locations_);
}

const std::string& cfg::Server::getRoot() const
{
    return (root_);
}

const std::string& cfg::Server::getIndex() const
{
    return (index_);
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

void cfg::Server::setServerName(const std::string& serverName)
{
    serverName_ = serverName;
}

void cfg::Server::setRoot(const std::string& root)
{
    root_ = root;
}

void cfg::Server::setIndex(const std::string& index)
{
    index_ = index;
}

void cfg::Server::setClientMaxBodySize(std::size_t size)
{
    clientMaxBodySize_ = size;
}


// =========================== Adders ===========================

void cfg::Server::addListen(const std::string& ip, uint16_t port)
{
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

// =========================== Methods ===========================

