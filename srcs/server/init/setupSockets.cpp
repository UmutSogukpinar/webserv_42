// ===== Built-in includes =====
#include <fstream>
#include <fcntl.h>
#include <cstring>

// ===== Custom includes =====
#include "server/Server.hpp"
#include "server/exceptions/ServerError.hpp"
#include "utils.hpp"

// Log stream declaration
extern std::ofstream g_accessLog;

/**
 * @brief Builds listener groups from config:
 *
 * Iterates over all servers and their listen directives, grouping servers by
 * their listen address and port. For each unique listen directive, a ListenerRuntime
 * is created that holds pointers to all servers that listen on that address/port.
 */
std::map<cfg::ListenDirective, core::ListenerRuntime>
core::Server::buildListenerGroupsFromConfig()
{
	std::map<cfg::ListenDirective, ListenerRuntime> listenerGroups;
    const std::vector<cfg::Server>& servers = config_.getServers();

    if (servers.empty()) throw std::runtime_error("No servers configured");

	std::vector<cfg::Server>::const_iterator server = servers.begin();
	for (; server != servers.end(); ++server)
	{
        cfg::Server& srv = const_cast<cfg::Server&>(*server);
        const std::vector<cfg::ListenDirective>&
		listens = srv.getListenDirectives();

        if (listens.empty()) continue;

		std::vector<cfg::ListenDirective>::
		const_iterator listenIt = listens.begin();
		for (; listenIt != listens.end(); ++listenIt)
		{
            const cfg::ListenDirective& key = *listenIt;

			ListenerRuntime & lr = listenerGroups[key];
            lr.addServer(&srv);

            // first server becomes default unless explicit default exists
            if (key.isDefault() || lr.getDefaultServer() == NULL) 
				lr.setDefaultServer(&srv);

            // map all server names for quick lookup later
            const std::vector<std::string>& names = srv.getServerNames();
			std::vector<std::string>::const_iterator name = names.begin();
			for (; name != names.end(); ++name)
				lr.addServerName(*name, &srv);
		}
    }

    if (listenerGroups.empty()) throw std::runtime_error("No listen directives found");
	return (listenerGroups);
}

/**
 * @brief Creates and initializes all UNIQUE listening sockets defined in the config.
 *
 * This opens exactly one socket per (ip,port) group and fills:
 * - ListenerRuntime.listenFd
 * - fdToListener_[listenFd] = ListenerRuntime
 *
 * @throws std::runtime_error if no listener groups exist.
 * @throws core::ServerError  if any socket syscall fails.
 */
void core::Server::setupListeningSockets(
	const std::map<cfg::ListenDirective, ListenerRuntime>& listenerGroups)
{
    if (listenerGroups.empty()) throw std::runtime_error("No listen groups built");

	std::map<cfg::ListenDirective, ListenerRuntime>::
	const_iterator listenerIt = listenerGroups.begin();
    for ( ; listenerIt != listenerGroups.end(); ++listenerIt)
    {
        const cfg::ListenDirective& ld = listenerIt->first;
        ListenerRuntime lr = listenerIt->second;

		lr.setListenFd(createListeningSocket(ld.getIp(), ld.getPort()));
        fdToListener_[lr.getListenFd()] = lr;

        g_accessLog << BLUE << INFO << RESET << SPACE
                    << "Listening on " << YELLOW
                    << ld.getIp() << ":" << ld.getPort()
                    << RESET << std::endl;
    }
}

/**
 * @brief Sets the given file descriptor to non-blocking mode.
 *
 * @param fd A valid file descriptor.
 *
 * @throws core::ServerError If fcntl(F_GETFL) or fcntl(F_SETFL) fails.
 */
void setNonBlocking(int fd)
{
	int flags = fcntl(fd, F_GETFL, 0);
	if (flags < 0) throw core::ServerError("fcntl(F_GETFL)");

	if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0)
		throw core::ServerError("fcntl(F_SETFL | O_NONBLOCK)");
}
