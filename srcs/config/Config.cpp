#include "Config.hpp"

// ================== Constructors & Destructor ==================

cfg::Config::Config() {}

cfg::Config::~Config() {}


// ========================== Getters ===========================

const std::vector<cfg::Server>& cfg::Config::getServers() const
{
    return (servers_);
}

// =========================== Methods ===========================

void cfg::Config::addServer(const cfg::Server& srv)
{
    servers_.push_back(srv);
}
