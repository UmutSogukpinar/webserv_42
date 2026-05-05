// ===== Standard includes =====
#include <iostream>
#include <fstream>
#include <set>

// ===== Custom includes =====
#include "../../includes/config/Config.hpp"
#include "../../includes/utils/utils.hpp"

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

// =========================== Setting Defaults ===========================

void cfg::Config::setDefaults()
{
    std::vector<cfg::Server>::iterator server;
    server = servers_.begin();
	for (; server != servers_.end(); ++server) server->setDefaults();
}

// =========================== Cascading ===========================

/**
 * Resolves and finalizes effective directive values for all servers and locations.
 *
 * Responsibilities:
 *  - Apply directive inheritance rules
 *  - Validate resolved directive consistency
 *  - Prepare configuration for runtime access
 */
void cfg::Config::cascade()
{
    std::vector<cfg::Server>::iterator server;
	try
    {
        server = servers_.begin();
		for (; server != servers_.end(); ++server) server->cascade();
	}
	catch(const std::exception& e)
    {
		std::cerr << e.what() << '\n';
	}

	g_accessLog << "\n" << INFO
                << " ======== Cascade completed ========"  
                << std::endl;
}

// =========================== Validations ===========================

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
    
    validateDefaultServers();
    std::vector<cfg::Server>::const_iterator server = servers_.begin();
    try
    {
        for (; server != servers_.end(); ++server) server->validate();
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

/**
 * @brief Validates that each address-port pair has only one default server.
 *
 * @throws std::runtime_error If a duplicate default server is found for the
 * same IP and port pair.
 */
void cfg::Config::validateDefaultServers() const
{
    std::set<cfg::ListenDirective> defaultServers;

    std::vector<cfg::Server>::const_iterator serverIt = servers_.begin();
    for (; serverIt != servers_.end(); ++serverIt)
    {
        const std::vector<ConfigValue<cfg::ListenDirective> >& 
        listens = serverIt->getListen();

        std::vector<ConfigValue<cfg::ListenDirective> >::
        const_iterator listenIt =listens.begin();
        for (; listenIt != listens.end(); ++listenIt)
        {
            const cfg::ListenDirective& listenEntry =listenIt->getValue();

            if (!listenEntry.isDefault()) continue ;

            if (defaultServers.find(listenEntry) != defaultServers.end())
            {
                throw std::runtime_error(
                    "duplicate default server for "
                    + listenEntry.getIp() + ":" + toStr(listenEntry.getPort())
                );
            }

            defaultServers.insert(listenEntry);
        }
    }
}

// =========================== Debug ============================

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
