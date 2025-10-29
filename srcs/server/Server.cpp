// Local Includes
#include "Server.hpp"
#include "utils.hpp"

// Simple signal flag for graceful stop (Ctrl+C)
static volatile sig_atomic_t g_running = 1;

/** @brief Signal handler for SIGINT to stop the server gracefully.
 * 
 * @param signum (int): The signal number (unused).
 * 
 * @return void
 */
static void handle_sigint(int)
{
	g_running = 0;
}

// Set file descriptor to non-blocking; returns true on success
/**
 * @brief Sets a file descriptor to non-blocking mode.
 * 
 * @param fd (int): The file descriptor to set.
 * 
 * @return (bool): True if successful, false otherwise.
 */
static bool set_non_blocking(int fd)
{
	int flags = fcntl(fd, F_GETFL, 0);
	if (flags == -1)
		return (false);

	return (fcntl(fd, F_SETFL, flags | O_NONBLOCK) != -1);
}

// ================== Constructors & Destructor ==================

/**
 * @brief Constructor for the Server class.
 *
 * Initializes the server with the given configuration file.
 *
 * @param configFile (string): The path to the configuration file.
 */
http::Server::Server(const std::string &configFile) : configFile_(configFile)
{
	std::cout	<< BLUE << INFO << RESET << SPACE
				<< "Server created with config file: "
				<< YELLOW << configFile_ << RESET << std::endl;
	// TODO: Initialization code if needed
}

/**
 * @brief Destructor for the Server class.
 *
 * Cleans up resources used by the server.
 */
http::Server::~Server()
{
	std::cout	<< RED << SHUTDOWN << RESET << SPACE
				<< "Server destroyed." << std::endl;
	// TODO: Cleanup resources if needed
}


// =========================== Methods ===========================

/**
 * @brief Runs the server.
 *
 * This function starts the server loop and listens for requests.
 *
 * @return void
 */
void http::Server::run()
{
	std::cout   << GREEN << RUNNING << RESET << SPACE
				<< "Server is running..." << std::endl;

	// Config placeholder (load from config later)
	const int PORT = 8080; // TODO: parse from configFile_

	// Handle shutdown (Ctrl+C)
	signal(SIGINT, handle_sigint);

	// Create and set up listening socket
	int server_fd = createListeningSocket(PORT);
	if (server_fd < 0)
		return;

	// Run main event loop
	serveLoop(server_fd, PORT);
}

// TODO: Remove this part later lol
// https://www.geeksforgeeks.org/cpp/socket-programming-in-cpp/

/**
 * @brief Creates a listening socket on the specified port.
 *
 * @param port (int): The port number to listen on.
 * 
 * @return (int): The file descriptor of the listening socket, or -1 on error.
 */
int http::Server::createListeningSocket(int port)
{
	int server_fd = socket(AF_INET, SOCK_STREAM, 0); // TODO: Consider replacing 0 with TCP_PROT for readability lol
	if (server_fd < 0)
	{
		std::cerr << RED << ERROR << RESET << SPACE
				  << "socket() failed: " << std::strerror(errno) << std::endl;
		return (-1);
	}

	int opt = 1;
	(void)setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

// Allow multiple binds to the same address/port
#ifdef SO_REUSEPORT // TODO: do I need to check for OS support?
	(void)setsockopt(server_fd, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt));
#endif

	// ! Requirement: set the socket to non-blocking mode (will still use select)
	(void)set_non_blocking(server_fd); // ? Basically ensures accept() recv() etc. won't block the server loop

	sockaddr_in addr;
	std::memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	addr.sin_port = htons(port);

	if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0)
	{
		std::cerr << RED << ERROR << RESET << SPACE
				  << "bind() failed on port " << port << ": "
				  << std::strerror(errno) << std::endl;
		close(server_fd);
		return (-1);
	}

	if (listen(server_fd, SOMAXCONN) < 0) // ? SOMAXCONN is the maximum (connections) allowed by the system
	{
		std::cerr << RED << ERROR << RESET << SPACE
				  << "listen() failed: " << std::strerror(errno) << std::endl;
		close(server_fd);
		return (-1);
	}

	std::cout << BLUE << INFO << RESET << SPACE
			  << "Listening on 0.0.0.0:" << port << std::endl;

	return (server_fd);
}

/**
 * @brief Main server loop to handle incoming connections and data.
 *
 * @param server_fd (int): The file descriptor of the listening socket.
 * @param port (int): The port number the server is listening on.
 *
 * @return void
 */
void http::Server::serveLoop(int server_fd, int /*port*/) // TODO: check if port will be used
{
	fd_set master, readfds;
	FD_ZERO(&master); // ? tracks all active FDs (listening + client sockets)
	FD_ZERO(&readfds); // ? temp set to monitor readable FDs

	FD_SET(server_fd, &master);
	int max_fd = server_fd;

	std::vector<int> clients; // maintain list of client fds

	// TODO: understand how select() works
	while (g_running)
	{
		readfds = master; // copy
		int activity = select(max_fd + 1, &readfds, 0, 0, 0); // ? basically blocks the process until one of the fds is ready
		if (activity < 0)
		{
			if (errno == EINTR)
				continue;

			std::cerr << RED << ERROR << RESET << SPACE
					  << "select() failed: " << std::strerror(errno) << std::endl;

			break;
		}

		// ? If socket is readable, it means a new client is trying to connect
		if (FD_ISSET(server_fd, &readfds))
			acceptConnections(server_fd, master, max_fd, clients);

		// Basically read and handle data from clients
		handleClients(master, readfds, clients);
	}

	// CLoses ALL sockets and cleans the master set
	closeAll(server_fd, master, clients);
}

/**
 * @brief Accepts new incoming connections.
 *
 * @param server_fd (int): The file descriptor of the listening socket.
 * @param master (fd_set &): The master set of file descriptors.
 * @param max_fd (int &): The current maximum file descriptor value.
 * @param clients (std::vector<int> &): The list of connected client file descriptors.
 *
 * @return void
 */
void http::Server::acceptConnections(int server_fd, fd_set &master, int &max_fd, std::vector<int> &clients)
{
	for (;;)
	{
		sockaddr_in cliaddr;
		socklen_t len = sizeof(cliaddr);
		int cfd = accept(server_fd, (struct sockaddr*)&cliaddr, &len);
		if (cfd < 0)
		{
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				break; // no more connections to accept

			std::cerr << RED << ERROR << RESET << SPACE
					  << "accept() failed: " << std::strerror(errno) << std::endl;
			break;
		}

		// TODO: Understand why non-blocking on client sockets causes issues with recv in handleClients
		// Basically study this part of the code more deeply lol

		// Optional: set clients non-blocking too (keeps loop snappy)
		(void)set_non_blocking(cfd);

		FD_SET(cfd, &master);
		if (cfd > max_fd)
			max_fd = cfd;

		clients.push_back(cfd);

		std::cout << BLUE << INFO << RESET << SPACE
				  << "Accepted client fd " << cfd << std::endl;
	}
}

/**
 * @brief Handles data from connected clients.
 *
 * @param master (fd_set &): The master set of file descriptors.
 * @param readfds (fd_set &): The set of file descriptors ready for reading.
 * @param clients (std::vector<int> &): The list of connected client file descriptors.
 *
 * @return void
 */
void http::Server::handleClients(fd_set &master, fd_set &readfds, std::vector<int> &clients)
{
	for (std::size_t i = 0; i < clients.size(); )
	{
		int cfd = clients[i];
		if (!FD_ISSET(cfd, &readfds)) { ++i; continue; }

		char buf[BUFFER_SIZE];
		std::string request;

		for (;;)
		{
			ssize_t n = recv(cfd, buf, sizeof(buf), 0);
			if (n > 0)
			{
				request.append(buf, (std::size_t)n);
				if (request.find("\r\n\r\n") != std::string::npos) // ! end of HTTP headers
					break; // stop after headers for minimal server

				continue;
			}
			if (n == 0)
				break; // client closed

			if (errno == EAGAIN || errno == EWOULDBLOCK)
				break; // no more data now

			std::cerr << RED << ERROR << RESET << SPACE
					  << "recv() failed: " << std::strerror(errno) << std::endl;
			break;
		}

		if (!request.empty())
		{
			std::cout << YELLOW << DEBUG << RESET << SPACE
					  << "Request (fd " << cfd << "):\n" << request << std::endl;
		}

		// TODO: Parse with RequestParser
		// TODO: Route with Router and build Response
		// TODO: Invoke CGIHandler if needed

		// Minimal HTTP response // TODO: Replace with real implementation
		const std::string body = "Hello World\n";
		std::ostringstream oss;
		oss << "HTTP/1.1 200 OK\r\n"
			<< "Content-Length: " << body.size() << "\r\n"
			<< "Content-Type: text/plain; charset=utf-8\r\n"
			<< "Connection: close\r\n\r\n"
			<< body;
		std::string resp = oss.str();
		(void)send(cfd, resp.c_str(), resp.size(), 0);

		close(cfd);
		FD_CLR(cfd, &master);

		clients[i] = clients.back();
		clients.pop_back();

		continue; // don't increment i, new element at i
	}
}

/**
 * @brief Closes all client connections and the server socket.
 *
 * @param server_fd (int): The file descriptor of the listening socket.
 * @param master (fd_set &): The master set of file descriptors.
 * @param clients (std::vector<int> &): The list of connected client file descriptors.
 *
 * @return void
 */
void http::Server::closeAll(int server_fd, fd_set &master, std::vector<int> &clients)
{
	for (std::size_t i = 0; i < clients.size(); ++i)
	{
		if (clients[i] >= 0)
		{
			close(clients[i]);
			FD_CLR(clients[i], &master);
		}
	}

	clients.clear();

	if (server_fd >= 0)
		close(server_fd);

	std::cout << RED << SHUTDOWN << RESET << SPACE
			  << "Server stopped." << std::endl;
}
