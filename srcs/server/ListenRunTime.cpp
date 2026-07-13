// ===== Custom includes =====
#include "../../includes/server/Server.hpp"

core::ListenerRuntime::ListenerRuntime() 
    : defaultServer_(NULL) {}

core::ListenerRuntime::~ListenerRuntime() {}

// ======= Getters && Setters =====

const cfg::Server* core::ListenerRuntime::getDefaultServer() const
{
    return (defaultServer_);
}

const std::vector<const cfg::Server*>& core::ListenerRuntime::getServers() const
{
    return (servers_);
}

size_t core::ListenerRuntime::getMaxBodySize() const
{
    if (!defaultServer_) return (0);

    return (defaultServer_->getClientMaxBodySize().getValue());
}

void core::ListenerRuntime::setDefaultServer(const cfg::Server* server)
{
    defaultServer_ = server;
}

void core::ListenerRuntime::addServer(const cfg::Server* server)
{
    servers_.push_back(server);
}
