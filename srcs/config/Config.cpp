// ===== Standard includes =====
#include <iostream>
#include <fstream>

// ===== Custom includes =====
#include "../../includes/config/Config.hpp"
#include "../../includes/utils/utils.hpp"

// * ======= Extern global log(s) =======

extern std::ofstream g_accessLog;

// * ================== Constructors & Destructor ==================

cfg::Config::Config() {}

cfg::Config::~Config() {}


// * ========================== Getters ===========================

const std::vector<cfg::Server>& cfg::Config::getServers() const
{
    return (servers_);
}

// * =========================== Methods ===========================

void cfg::Config::addServer(const cfg::Server& srv)
{
    servers_.push_back(srv);
}

/**
 * Resolves and finalizes effective directive values for all servers and locations.
 *
 * Responsibilities:
 *  - Apply directive inheritance rules
 *  - Validate resolved directive consistency
 *  - Prepare configuration for runtime access
 */
void cfg::Config::resolveDirectives()
{
    std::vector<cfg::Server>::iterator server;
	try{
		for (server = servers_.begin(); server != servers_.end(); ++server)
            server->resolveDirectives();
	}
	catch(const std::exception& e){
		std::cerr << e.what() << '\n';
	}
	g_accessLog << "\n" << INFO
                << " ======== Resolution completed ========"  
                << std::endl;
}

/**
 * Validates the entire configuration.
 *
 * Iterates over all server blocks and invokes their individual
 * validation routines.
 *
 * @throws std::exception if any server validation fails
 */

void cfg::Config::validate() const
{
    if (servers_.empty()) 
        throw std::runtime_error("config error: no server blocks defined");
    
    std::vector<cfg::Server>::const_iterator server;
    try
    {
        for (server = servers_.begin(); server != servers_.end(); ++server) server->validate();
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

// * =========================== Debug ============================

void cfg::Config::debugPrint() const
{
    g_accessLog << "\n" << INFO << " Config Attributes "
                << "Config {\n";

	std::vector<cfg::Server>::const_iterator server = servers_.begin();

    size_t index = 1;
    for (; server != servers_.end(); ++server, ++index)
    {
        g_accessLog << "===== Server " << index << " =====\n";
        server->debugPrint();
        g_accessLog << "\n";
    }

    g_accessLog << "}" << std::endl;
}
