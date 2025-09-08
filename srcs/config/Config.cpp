#include "Config.hpp"

// ================== Constructors & Destructor ==================

Config::Config() {}

Config::~Config() {}


// ========================== Getters ===========================



const std::vector<cfg::Server>& Config::getServers() const
{
    return (servers_);
}


// =========================== Methods ===========================

void Config::addServer(const cfg::Server& srv)
{
    servers_.push_back(srv);
}
