// ===== Standard includes =====
#include <fstream>
#include <set>
#include <sys/epoll.h>

// ===== Custom includes =====
#include "server/Server.hpp"
#include "server/exceptions/ServerError.hpp"
#include "server/context/ASocketContext.hpp"
#include "utils.hpp"
#include "Response.hpp"
#include "config/ConfigValue.hpp"
#include "config/directives/ListenDirective.hpp"

// * ================== Constructor & Destructor ==================

extern std::ofstream g_accessLog;

// ctor
core::Server::Server(const cfg::Config &config)
: config_(config), epfd_(epoll_create1(EPOLL_CLOEXEC))
{
	if (epfd_ == INVALID_EPFD) throw core::ServerError("epoll_create1()");
	ASocketContext::setEpollFd(epfd_);

	buildListenerGroupsFromConfig();
	setupListeningSockets();
	registerListenSockets();

	g_accessLog	<< INFO << SPACE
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
	std::map<cfg::ListenDirective, ListenerRuntime>::iterator listener = listeners_.begin();
    for (; listener != listeners_.end(); ++listener)
    {
        int fd = listener->second.getListenFd();
        if (fd >= 0) close(fd);
        listener->second.setListenFd(INVALID_FD);
    }

    // Clear runtime indexes
    fdToListener_.clear();
    listeners_.clear();

    // Close epoll fd
    if (epfd_ >= 0) close(epfd_);
    epfd_ = INVALID_EPFD;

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
 * @brief Runs the server.
 *
 * Starts the server loop and listens for requests.
 *
 * @return void
 */
void core::Server::run()
{
	g_accessLog	<< GREEN << RUNNING << RESET << SPACE
				<< "Server is running..." << std::endl;

	signal(SIGINT, handle_sigint);

	// Run main event loop
	serveLoop();
}
