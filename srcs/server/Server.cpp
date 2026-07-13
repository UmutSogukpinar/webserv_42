// ===== Built-in includes =====
#include <iostream>
#include <sys/epoll.h>
#include <unistd.h>

// ===== Custom includes =====
#include "../../includes/server/Server.hpp"
#include "../../includes/server/context/ASocketContext.hpp"
#include "../../includes/server/exceptions/ServerError.hpp"
#include "../../includes/utils/utils.hpp"

// ================== Constructor & Destructor ==================

// ctor
core::Server::Server(const cfg::Config &config)
: epfd_(fd::INVALID_EPFD), config_(config)
{
	try
	{
		epfd_ = epoll_create1(EPOLL_CLOEXEC);
		if (epfd_ == fd::INVALID_EPFD)
			throw core::ServerError("epoll_create1()");
		ASocketContext::setEpollFd(epfd_);

		ListenerGroups listenerGroups = buildListenerGroups();
		initializeListeners(listenerGroups);
	}
	catch (...)
	{
		cleanup();
		throw ;
	}

	std::cout	<< BLUE << INFO << RESET << SPACE
				<< "HTTP Server initialized" << std::endl;
}

// destructor
core::Server::~Server()
{
	cleanup();

    std::cout	<< RED << SHUTDOWN << RESET << SPACE
                << "HTTP Server destroyed." << std::endl;
}

/**
 * @brief Releases resources owned by the server initialization layer.
 *
 * Deletes listener contexts, closes listening sockets and the epoll
 * descriptor, and clears runtime queues. The operation is idempotent so it
 * can be used both for constructor rollback and normal destruction.
 */
void core::Server::cleanup()
{
	std::vector<ASocketContext*>::iterator ctxIt = ownedCtx_.begin();
	for (; ctxIt != ownedCtx_.end(); ++ctxIt)
		if (ASocketContext::isRegistered(*ctxIt)) delete *ctxIt;
	ownedCtx_.clear();

	ListenerRuntimeMap::iterator listener = listenerRuntimes_.begin();
    for (; listener != listenerRuntimes_.end(); ++listener)
    {
		const int listenFd = listener->first;
		if (listenFd >= 0) close(listenFd);
    }

	listenerRuntimes_.clear();
	readyQueue_.clear();

    if (epfd_ >= 0) close(epfd_);
    epfd_ = fd::INVALID_EPFD;
	ASocketContext::setEpollFd(fd::INVALID_EPFD);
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
	serveLoop();
}
