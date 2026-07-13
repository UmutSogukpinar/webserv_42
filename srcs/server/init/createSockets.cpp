// ===== System includes =====
#include <arpa/inet.h>
#include <cstring>
#include <fcntl.h>
#include <netinet/in.h> 
#include <sys/socket.h>
#include <stdexcept>
#include <unistd.h>
#include <fstream>

// ===== Custom includes =====
#include "server/Server.hpp"
#include "server/exceptions/ServerError.hpp"
#include "constants/ConfigConstants.hpp"
#include "utils.hpp"

/**
 * @brief Sets the given file descriptor to non-blocking mode.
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

/**
 * @brief Creates an IPv4 TCP socket.
 *
 * @return int The created socket file descriptor.
 *
 * @throws core::ServerError If socket() fails.
 */
static int createSocket()
{
	int fd = socket(AF_INET, SOCK_STREAM, 0);

	if (fd < 0) throw core::ServerError("socket");

	return (fd);
}

/**
 * @brief Enables address reuse on the given socket.
 *
 * This allows the server to bind to the same address again shortly after
 * being restarted, even if the previous socket is still in TIME_WAIT.
 *
 * @param fd A valid socket file descriptor.
 *
 * @throws core::ServerError If setsockopt(SO_REUSEADDR) fails.
 */
static void enableReuseAddress(int fd)
{
	int opt = 1;

	if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
		throw core::ServerError("setsockopt(SO_REUSEADDR)");
}

/**
 * @brief Creates and initializes an IPv4 socket address.
 *
 * @param ip   IPv4 address as string, such as "127.0.0.1" or "0.0.0.0".
 * @param port TCP port in host byte order.
 *
 * @return sockaddr_in Initialized IPv4 socket address.
 *
 * @throws std::runtime_error If the given IPv4 address is invalid.
 */
static sockaddr_in createAddress(const std::string &ip, uint16_t port)
{
	sockaddr_in addr;

	std::memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(port);

	if (ip == config_defaults::IP)
		addr.sin_addr.s_addr = htonl(INADDR_ANY);
	else if (inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) != 1)
		throw std::runtime_error("inet_pton: invalid IPv4 address: " + ip);

	return (addr);
}

/**
 * @brief Binds a socket to the given IPv4 address.
 *
 * @param fd   A valid socket file descriptor.
 * @param addr Initialized IPv4 socket address.
 * @param ip   IPv4 address string used for error reporting.
 * @param port TCP port used for error reporting.
 *
 * @throws core::ServerError If bind() fails.
 */
static void bindSocket(
	int fd,
	const sockaddr_in &addr,
	const std::string &ip,
	uint16_t port
)
{
	if (bind(fd, reinterpret_cast<const sockaddr *>(&addr), sizeof(addr)) < 0)
	{
		std::ostringstream oss;

		oss << "bind(" << ip << ":" << port << ")";
		throw core::ServerError(oss.str());
	}
}

/**
 * @brief Marks the socket as a passive listening socket.
 *
 * @param fd A valid socket file descriptor.
 *
 * @throws core::ServerError If listen() fails.
 */
static void listenSocket(int fd)
{
	if (listen(fd, SOMAXCONN) < 0) throw core::ServerError("listen");
}

/**
 * @brief Writes a successful listening socket message to the access log.
 *
 * @param ip   IPv4 address the socket is listening on.
 * @param port TCP port the socket is listening on.
 */
static void logListeningSocket(const std::string &ip, uint16_t port)
{
	g_accessLog << BLUE << INFO << RESET << SPACE
				<< "Listening on " << ip << ": " << port
				<< std::endl;
}

/**
 * @brief Creates a TCP listening socket bound to the given IPv4 address and port.
 *
 * The socket is created, configured with SO_REUSEADDR, bound to the given
 * address, marked as listening, and finally switched to non-blocking mode.
 *
 * @param ip   IPv4 address as string, such as "127.0.0.1" or "0.0.0.0".
 * @param port TCP port in host byte order.
 *
 * @return int The listening socket file descriptor.
 *
 * @throws core::ServerError
 *         If socket(), setsockopt(), bind(), listen(), or fcntl() fails.
 *
 * @throws std::runtime_error
 *         If the IPv4 address string is invalid.
 */
int core::Server::createListeningSocket(const std::string &ip, uint16_t port)
{
	int fd = createSocket();

	try
	{
		enableReuseAddress(fd);

		sockaddr_in addr = createAddress(ip, port);

		bindSocket(fd, addr, ip, port);
		listenSocket(fd);
		setNonBlocking(fd);
		logListeningSocket(ip, port);
	}
	catch (...)
	{
		close(fd);
		throw ;
	}

	return (fd);
}
