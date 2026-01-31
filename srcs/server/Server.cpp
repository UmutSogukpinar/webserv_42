// ===== Standard includes =====
#include <fstream>
#include <set>
#include <sys/epoll.h>

// ===== Custom includes =====
#include "server/Server.hpp"
#include "server/exceptions/ServerError.hpp"
#include "utils.hpp"
#include "Response.hpp"
#include "config/ConfigValue.hpp"
#include "config/directives/ListenDirective.hpp"


// * ================== Constructor & Destructor ==================

extern std::ofstream g_accessLog;

// ctor
http::Server::Server(const cfg::Config &config)
: config_(config),
listenSockets_(setupListeningSockets()),
epfd_(epoll_create1(EPOLL_CLOEXEC))
{
	if (epfd_ == INVALID_EPFD)
		throw http::ServerError("epoll_create1()");

	register_listen_sockets();
	g_accessLog	<< INFO << SPACE
				<< "HTTP Server initialized" << std::endl;
}

// destructor
http::Server::~Server()
{
	std::set<int>::iterator listenSocket = listenSockets_.begin();
	for (; listenSocket != listenSockets_.end(); ++listenSocket)
	{
		if (*listenSocket >= 0) close(*listenSocket);
	}

	listenSockets_.clear();

	g_accessLog << SHUTDOWN << RESET << SPACE
				<< "HTTP Server destroyed." << std::endl;
}

// * =========================== Methods ===========================

// Simple signal flag for graceful stop (Ctrl+C)
volatile sig_atomic_t g_running = 1;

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

	// Run main event loop
	serveLoop();
}
