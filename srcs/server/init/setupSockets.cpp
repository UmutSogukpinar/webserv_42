// ===== Custom includes =====
#include <fstream>

// ===== Standard includes =====
#include "server/Server.hpp"
#include "server/exceptions/ServerError.hpp"
#include "utils.hpp"

// Log stream declaration
std::ofstream g_accessLog;

/**
 * @brief Creates and initializes all listening sockets defined in the config.
 *
 * @return std::set<int> A set of listening socket file descriptors.
 *
 * @throws std::runtime_error 
 * 			If no listen directives exist in the configuration.
 * 
 * @throws http::ServerError 
 * 			If any socket syscall fails (socket/setsockopt/bind/listen/fcntl).
 */
std::set<int> http::Server::setupListeningSockets()
{
	std::vector<cfg::ListenDirective> listens = collectListensFromConfig();

	if (listens.empty()) throw std::runtime_error("No listen directives found");

	std::set<int> fds;

	std::vector<cfg::ListenDirective>::const_iterator listen = listens.begin();
	for (; listen != listens.end(); ++listen)
	{
		const std::string& ip = listen->getIp();
		const uint16_t port  = listen->getPort();

		int fd = createListeningSocket(ip, port);

		g_accessLog << BLUE << INFO << RESET << SPACE
					<< "Listening on " << YELLOW
					<< ip << ":" << port
					<< RESET << std::endl;

		fds.insert(fd);
	}

	return (fds);
}

/**
 * @brief Collects all listen directives from the loaded configuration.
 *
 * Iterates over all configured server blocks and extracts their listen directives
 * into a flat list. This function does not validate duplicates; 
 * it simply collects.
 *
 * @return std::vector<cfg::ListenDirective> A flat list of listen directives.
 *
 * @throws std::runtime_error If no servers are configured.
 */
std::vector<cfg::ListenDirective>
http::Server::collectListensFromConfig() const
{
	const std::vector<cfg::Server> &servers = config_.getServers();

	if (servers.empty()) throw std::runtime_error("No servers configured");

	std::vector<cfg::ListenDirective> out;
	std::vector<cfg::Server>::const_iterator server = servers.begin();

	for (; server != servers.end(); ++server)
	{
		const std::vector<ConfigValue<cfg::ListenDirective>> &listens =
			server->getListen();

		std::vector<ConfigValue<cfg::ListenDirective>>::const_iterator listen =
			listens.begin();

		for (; listen != listens.end(); ++listen)
		{
			out.push_back(listen->getValue());
		}
	}

	return (out);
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
		{
			throw std::runtime_error("inet_pton: invalid IPv4 address: " + ip);
		}

		if (bind(fd,
				reinterpret_cast<const sockaddr *>(&addr),
				sizeof(addr)) < 0)
			throw http::ServerError(
				"bind(" + ip + ":" + std::to_string(port) + ")"
			);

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
void http::Server::setNonBlocking(int fd)
{
	int flags = fcntl(fd, F_GETFL, 0);
	if (flags < 0) throw http::ServerError("fcntl(F_GETFL)");

	if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0)
		throw http::ServerError("fcntl(F_SETFL | O_NONBLOCK)");
}
