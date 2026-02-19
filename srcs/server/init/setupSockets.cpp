// ===== Custom includes =====
#include <fstream>

// ===== Standard includes =====
#include "server/Server.hpp"
#include "server/exceptions/ServerError.hpp"
#include "utils.hpp"
#include <cstring>

// Log stream declaration
std::ofstream g_accessLog;

/**
 * @brief Builds listener groups from config:
 *
 * Iterates over all servers and their listen directives, grouping servers by
 * their listen address and port. For each unique listen directive, a ListenerRuntime
 * is created that holds pointers to all servers that listen on that address/port.
 */
void http::Server::buildListenerGroupsFromConfig()
{
    const std::vector<cfg::Server>& servers = config_.getServers();

    if (servers.empty())
        throw std::runtime_error("No servers configured");

	std::vector<cfg::Server>::const_iterator server = servers.begin();
	for (; server != servers.end(); ++server)
	{
        cfg::Server& srv = const_cast<cfg::Server&>(*server);
        const std::vector<cfg::ListenDirective> & listens = srv.getListenDirectives();

        if (listens.empty()) continue;

		std::vector<cfg::ListenDirective>::const_iterator listen = listens.begin();
		for (; listen != listens.end(); ++listen)
		{
            const cfg::ListenDirective& key = *listen;

			ListenerRuntime & lr = listeners_[key];
            lr.addServer(&srv);

            // first server becomes default unless explicit default exists
            if (key.isDefault() || lr.getDefaultServer() == NULL) lr.setDefaultServer(&srv);

            // map all server names for quick lookup later
            const std::vector<std::string>& names = srv.getServerNames();
			std::vector<std::string>::const_iterator name = names.begin();
			for (; name != names.end(); ++name) lr.addServerName(*name, &srv);
		}
    }

    if (listeners_.empty()) throw std::runtime_error("No listen directives found");
}

/**
 * @brief Creates and initializes all UNIQUE listening sockets defined in the config.
 *
 * This opens exactly one socket per (ip,port) group and fills:
 * - ListenerRuntime.listenFd
 * - fdToListener_[listenFd] = &ListenerRuntime
 *
 * @throws std::runtime_error if no listener groups exist.
 * @throws http::ServerError  if any socket syscall fails.
 */
void http::Server::setupListeningSockets()
{
    if (listeners_.empty())
        throw std::runtime_error("No listen groups built (listeners_ is empty)");

	std::map<cfg::ListenDirective, ListenerRuntime>::iterator listenersNode = listeners_.begin();
    for ( ; listenersNode != listeners_.end(); ++listenersNode)
    {
        const cfg::ListenDirective& key = listenersNode->first;
        ListenerRuntime & lr = listenersNode->second;

		lr.setListenFd(createListeningSocket(key.getIp(), key.getPort()));
        fdToListener_[lr.getListenFd()] = &lr;

        g_accessLog << BLUE << INFO << RESET << SPACE
                    << "Listening on " << YELLOW
                    << key.getIp() << ":" << key.getPort()
                    << RESET << std::endl;
    }
}

/**
 * @brief Creates a TCP listening socket bound to the given IPv4 address and port.
 *
 * The special IPv4 address "0.0.0.0" is treated as 
 * INADDR_ANY (bind all interfaces).
 *
 * @param ip   IPv4 address as string (e.g. "127.0.0.1", "0.0.0.0").
 * @param port TCP port in host byte order.
 *
 * @return int The listening socket file descriptor.
 *
 * @throws http::ServerError  
 * 			If any socket syscall fails (socket/setsockopt/bind/listen/fcntl).
 * 
 * @throws std::runtime_error 
 * 			If the IPv4 address string is invalid (inet_pton != 1).
 *
 * @note This function closes the created socket 
 * if an exception occurs after socket() succeeds.
 */
int http::Server::createListeningSocket(const std::string &ip, uint16_t port)
{
	int fd = socket(AF_INET, SOCK_STREAM, 0);

	if (fd < 0) throw http::ServerError("socket");

	try
	{
		int opt = 1;
		if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
			throw http::ServerError("setsockopt(SO_REUSEADDR)");

		sockaddr_in addr;
		std::memset(&addr, 0, sizeof(addr));
		addr.sin_family = AF_INET;
		addr.sin_port   = htons(port);

		if (ip == IPV4_ANY_ADDRESS) addr.sin_addr.s_addr = htonl(INADDR_ANY);
		else if (inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) != 1)
			throw std::runtime_error("inet_pton: invalid IPv4 address: " + ip);

        if (bind(fd, reinterpret_cast<const sockaddr *>(&addr), sizeof(addr)) < 0)
        {
            std::ostringstream oss;
            oss << "bind(" << ip << ":" << port << ")";
            throw http::ServerError(oss.str());
        }

		if (listen(fd, SOMAXCONN) < 0) throw http::ServerError("listen");

		setNonBlocking(fd);

		g_accessLog << BLUE << INFO << RESET << SPACE
					<< "Listening on " << ip << ": " << port 
					<< std::endl;
	}
	catch (...)
	{
		close(fd);
		throw ;
	}

	return (fd);
}

/**
 * @brief Sets the given file descriptor to non-blocking mode.
 *
 * @param fd A valid file descriptor.
 *
 * @throws http::ServerError If fcntl(F_GETFL) or fcntl(F_SETFL) fails.
 */
void setNonBlocking(int fd)
{
	int flags = fcntl(fd, F_GETFL, 0);
	if (flags < 0) throw http::ServerError("fcntl(F_GETFL)");

	if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0)
		throw http::ServerError("fcntl(F_SETFL | O_NONBLOCK)");
}
