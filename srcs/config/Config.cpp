#include <iostream>
#include <fstream>
#include "Config.hpp"

// ======= Extern global log(s) =======

extern std::ofstream g_accessLog;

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

// =========================== Debug ============================

void cfg::Config::debugPrint() const
{
    g_accessLog << "\nConfig {\n";
    for (size_t i = 0; i < servers_.size(); ++i)
    {
        g_accessLog << "===== Server " << i + 1 << " =====" << std::endl;
        servers_[i].debugPrint();
        g_accessLog << std::endl;
    }

    g_accessLog << "}\n";

}