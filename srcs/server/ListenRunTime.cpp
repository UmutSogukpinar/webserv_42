#include "server/Server.hpp"

// ======= Constructors / Destructors =====

http::ListenerRuntime::ListenerRuntime(int listenFd, cfg::Server* defaultServer)
    : listenFd_(listenFd), defaultServer_(defaultServer) {}
    
http::ListenerRuntime::ListenerRuntime() 
    : listenFd_(INVALID_FD), defaultServer_(NULL) {}

http::ListenerRuntime::~ListenerRuntime() {}

// ======= Getters =====

int http::ListenerRuntime::getListenFd() const
{
    return (listenFd_);
}

cfg::Server* http::ListenerRuntime::getDefaultServer() const
{
    return (defaultServer_);
}

const std::map<std::string, cfg::Server*>& http::ListenerRuntime::getNameMap() const
{
    return (nameMap_);
}

const std::vector<cfg::Server*>& http::ListenerRuntime::getServers() const
{
    return (servers_);
}

// ======= Setters =====

void http::ListenerRuntime::setDefaultServer(cfg::Server* server)
{
    defaultServer_ = server;
}

void http::ListenerRuntime::addServer(cfg::Server* server)
{
    servers_.push_back(server);
}

void http::ListenerRuntime::addServerName(const std::string& name, cfg::Server* server)
{
    nameMap_[name] = server;
}

void http::ListenerRuntime::setListenFd(int listenFd)
{
    listenFd_ = listenFd;
}
