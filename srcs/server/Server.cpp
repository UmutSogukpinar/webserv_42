// ===== Built-in includes =====
#include <set>
#include <fstream>
#include <iostream>
#include <sys/epoll.h>

// ===== Custom includes =====
#include "../../includes/server/Server.hpp"
#include "../../includes/server/exceptions/ServerError.hpp"
#include "../../includes/utils/utils.hpp"
#include "../../includes/config/ConfigValue.hpp"
#include "../../includes/config/directives/ListenDirective.hpp"

// ================== Constructor & Destructor ==================

// ctor
core::Server::Server(const cfg::Config &config)
: epfd_(epoll_create1(EPOLL_CLOEXEC)), config_(config)
{
	if (epfd_ == fd::INVALID_EPFD) throw core::ServerError("epoll_create1()");
	ASocketContext::setEpollFd(epfd_);

	std::map<cfg::ListenDirective, ListenerRuntime> listenerGroups =
		buildListenerGroupsFromConfig();
	setupListeningSockets(listenerGroups);
	registerListenSockets();

	std::cout	<< BLUE << INFO << RESET << SPACE
				<< "HTTP Server initialized" << std::endl;
}

// destructor
core::Server::~Server()
{
	// Delete all owned socket contexts
	std::vector<ASocketContext*>::iterator ctxIt = ownedCtx_.begin();
	for (; ctxIt != ownedCtx_.end(); ++ctxIt)
	{
		delete *ctxIt;
	}
	ownedCtx_.clear();

    // Close all listening sockets
	std::map<int, ListenerRuntime>::iterator listener = fdToListener_.begin();
    for (; listener != fdToListener_.end(); ++listener)
    {
        int fd = listener->first;
        if (fd >= 0) close(fd);
        listener->second.setListenFd(fd::INVALID_FD);
    }

    // Clear runtime indexes
    fdToListener_.clear();

    // Close epoll fd
    if (epfd_ >= 0) close(epfd_);
    epfd_ = fd::INVALID_EPFD;

    std::cout	<< RED << SHUTDOWN << RESET << SPACE
                << "HTTP Server destroyed." << std::endl;
}


// =========================== Methods ===========================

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
 * @brief Runs the server.
 *
 * Starts the server loop and listens for requests.
 *
 * @return void
 */
void core::Server::run()
{
	std::cout	<< GREEN << RUNNING << RESET << SPACE
				<< "Server is running..." << std::endl;

	signal(SIGINT, handle_sigint);
	signal(SIGPIPE, SIG_IGN);
	serveLoop();
}
