// Local Includes
#include "server/Server.hpp"
#include "utils.hpp"
#include "Response.hpp"
#include "config/ConfigValue.hpp"
#include "config/directives/ListenDirective.hpp"

#include <fstream>
#include <set>

// * ================== Constructor & Destructor ==================

extern std::ofstream g_accessLog;

http::Server::Server(const cfg::Config &config) : config_(config)
{
	g_accessLog	<< INFO << SPACE
				<< "HTTP Server initialized" << std::endl;
}

http::Server::~Server()
{
	std::vector<int>::iterator socket = sockets_.begin();
	for (; socket != sockets_.end(); ++socket)
	{
		if (*socket >= 0) close(*socket);
	}

	g_accessLog	<< SHUTDOWN << RESET << SPACE
				<< "HTTP Server destroyed." << std::endl;
}


// * =========================== Methods ===========================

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

/**
 * @brief Reads all available data from a client socket.
 *
 * @param cfd (int): Client file descriptor.
 * @param request (std::string &): Reference to store received data.
 *
 * @return void
 */
static void readClient(int cfd, std::string &request)
{
	char buf[BUFFER_SIZE];

	for (;;)
	{
		ssize_t n = recv(cfd, buf, sizeof(buf), 0);
		if (n > 0)
		{
			request.append(buf, static_cast<size_t>(n));
			if (request.find("\r\n\r\n") != std::string::npos) // end of HTTP headers
				break;
		}
		else
			break;
	}
}

static void sendResponse(int cfd, http::Response &res)
{
    std::string resp = res.build();
    (void)send(cfd, resp.c_str(), resp.size(), 0);
}

/**
 * @brief Runs the server.
 *
 * Starts the server loop and listens for requests.
 *
 * @return void
 */
void http::Server::run()
{
	g_accessLog   << GREEN << RUNNING << RESET << SPACE
				<< "Server is running..." << std::endl;

	signal(SIGINT, handle_sigint);
	sockets_ = setupListeningSockets();

	// Run main event loop
	serveLoop(server_fd, PORT);
}

/**
 * @brief Main server loop to handle incoming connections and data.
 *
 * @param server_fd (int): The file descriptor of the listening socket.
 * @param port (int): The port number the server is listening on.
 *
 * @return void
 */
void http::Server::serveLoop(int server_fd, int /*port*/)
{
	fd_set master, readfds;
	FD_ZERO(&master); // ? tracks all active FDs (listening + client sockets)
	FD_ZERO(&readfds); // ? temp set to monitor readable FDs

	FD_SET(server_fd, &master);
	int max_fd = server_fd;

	std::vector<int> clients; // maintain list of client fds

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
	for (size_t i = 0; i < clients.size();)
	{
		int cfd = clients[i];
		if (!FD_ISSET(cfd, &readfds)) { ++i; continue; }

		std::string request;
		readClient(cfd, request);

		if (!request.empty())
			std::cout << YELLOW << DEBUG << RESET << SPACE
					  << "Request (fd " << cfd << "):\n" << request << std::endl;

		http::Response res; // TODO: Parse the values from configFile_ later 
		res.setStatus(505);
		res.setHeader("Content-Type", "text/html");
		res.setBody("<html><body><h1>Hello from Webserv</h1></body></html>");

		sendResponse(cfd, res);

		close(cfd);
		FD_CLR(cfd, &master);

		clients[i] = clients.back();
		clients.pop_back();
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
