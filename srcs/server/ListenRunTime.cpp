// ===== Custom includes =====
#include "../../includes/server/Server.hpp"

// ======= Constructors / Destructors =====

core::ListenerRuntime::ListenerRuntime(int listenFd, cfg::Server* defaultServer)
    : listenFd_(listenFd), defaultServer_(defaultServer) {}
    
core::ListenerRuntime::ListenerRuntime() 
    : listenFd_(fd::INVALID_FD), defaultServer_(NULL) {}

core::ListenerRuntime::~ListenerRuntime() {}

// ======= Getters =====

int core::ListenerRuntime::getListenFd() const
{
    return (listenFd_);
}

cfg::Server* core::ListenerRuntime::getDefaultServer() const
{
    return (defaultServer_);
}

const std::map<std::string, cfg::Server*>& core::ListenerRuntime::getNameMap() const
{
    return (nameMap_);
}

const std::vector<cfg::Server*>& core::ListenerRuntime::getServers() const
{
    return (servers_);
}

size_t core::ListenerRuntime::getMaxBodySize() const
{
    if (!defaultServer_) return (0);

    return (defaultServer_->getClientMaxBodySize().getValue());
}

// ======= Setters =====

void core::ListenerRuntime::setDefaultServer(cfg::Server* server)
{
    defaultServer_ = server;
}

void core::ListenerRuntime::addServer(cfg::Server* server)
{
    servers_.push_back(server);
}

void core::ListenerRuntime::addServerName(const std::string& name, cfg::Server* server)
{
    nameMap_[name] = server;
}

void core::ListenerRuntime::setListenFd(int listenFd)
{
    listenFd_ = listenFd;
}
