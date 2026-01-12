#include <iostream>
#include <fstream>
#include "Config.hpp"
#include "utils.hpp"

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

/**
 * Validates the entire configuration.
 *
 * Iterates over all server blocks and invokes their individual
 * validation routines.
 *
 * @throws std::exception if any server validation fails
 */

void cfg::Config::validate()
{
    std::vector<cfg::Server>::iterator it;
    try
    {
        for (it = servers_.begin(); it != servers_.end(); ++it)
        {
            it->validate();
        }
    }
    catch(const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        throw ;
    }
    
    g_accessLog << "\n" << INFO
                << " ======== Validation completed ========"  
                << std::endl;
}

// =========================== Debug ============================

void cfg::Config::debugPrint() const
{
    g_accessLog << "\n" << INFO << " Config Attributes "
                << "Config {\n";
    for (size_t i = 0; i < servers_.size(); ++i)
    {
        g_accessLog << "===== Server " << i + 1 << " =====" << std::endl;
        servers_[i].debugPrint();
        g_accessLog << std::endl;
    }

    g_accessLog << "}\n";

}
