// ===== Built-in includes =====
#include <sys/epoll.h>
#include <unistd.h>

// ===== Custom includes =====
#include "server/Server.hpp"
#include "server/context/listener/ListenerContext.hpp"
#include "server/exceptions/ServerError.hpp"

/**
 * @brief Groups configured servers by their listening address.
 *
 * Servers sharing the same IP and port are attached to one ListenerRuntime,
 * allowing them to share a single listening socket.
 *
 * ListenerGroup --> map<ListenDirective, ListenerRuntime>
 *
 * @return Listener groups keyed by listen directive.
 *
 * @throws std::runtime_error If no servers or listen directives are found.
 */
core::Server::ListenerGroups core::Server::buildListenerGroups()
{
	ListenerGroups listenerGroups;
    const std::vector<cfg::Server>& servers = config_.getServers();

    if (servers.empty()) throw std::runtime_error("No servers configured");

	std::vector<cfg::Server>::const_iterator server = servers.begin();
	for (; server != servers.end(); ++server)
		addServerListeners(listenerGroups, *server);

    if (listenerGroups.empty())
		throw std::runtime_error("No listen directives found");

	return (listenerGroups);
}

/**
 * @brief Adds one server to each of its configured listener groups.
 *
 * Creates missing groups, attaches the server to their runtime, and selects
 * the first server or an explicitly marked server as the default.
 *
 * @param listenerGroups Groups being built from the configuration.
 * @param server Server configuration to attach to its listen directives.
 */
void core::Server::addServerListeners(
	ListenerGroups& listenerGroups,
	const cfg::Server& server)
{
	const std::vector<cfg::ListenDirective>& listens = server.getListenDirectives();
	std::vector<cfg::ListenDirective>::const_iterator listen = listens.begin();

	for (; listen != listens.end(); ++listen)
	{
		ListenerRuntime& runtime = listenerGroups[*listen];
		runtime.addServer(&server);

		if (listen->isDefault() || runtime.getDefaultServer() == NULL)
			runtime.setDefaultServer(&server);
	}
}

/**
 * @brief Creates and initializes all UNIQUE listening sockets defined in the config.
 *
 * This opens exactly one socket per (ip,port) group, stores its runtime,
 * creates the listener context, and registers it with epoll.
 *
 * @throws std::runtime_error if no listener groups exist.
 * @throws core::ServerError  if any socket syscall fails.
 */
void core::Server::initializeListeners(
	ListenerGroups& listenerGroups)
{
    if (listenerGroups.empty())
		throw std::runtime_error("No listen groups built");

	ListenerGroups::iterator listenerIt = listenerGroups.begin();
    for ( ; listenerIt != listenerGroups.end(); ++listenerIt)
		initializeListener(listenerIt->first, listenerIt->second);
}

/**
 * @brief Initializes one listening socket and its epoll context.
 *
 * @param directive Address and port used to create the listening socket.
 * @param runtime Routing metadata associated with the listener.
 *
 * @throws std::exception If socket creation, storage, or registration fails.
 */
void core::Server::initializeListener(
	const cfg::ListenDirective& directive,
	const ListenerRuntime& runtime)
{
	const int listenFd = createListeningSocket(
		directive.getIp(),
		directive.getPort()
	);
	bool fdStored = false;

	try
	{
		ListenerRuntimeMap::iterator stored = storeListenerRuntime(listenFd, runtime);
		fdStored = true;
		registerListenerContext(listenFd, stored->second);
	}
	catch (...)
	{
		if (!fdStored) close(listenFd);
		throw ;
	}
}

/**
 * @brief Stores listener routing metadata under its socket descriptor.
 *
 * @param listenFd Listening socket descriptor used as the map key.
 * @param runtime Routing metadata to copy into server-owned storage.
 *
 * @return Iterator pointing to the stored ListenerRuntime.
 *
 * @throws std::runtime_error If the descriptor already exists in the map.
 */
core::Server::ListenerRuntimeMap::iterator
core::Server::storeListenerRuntime(
	int listenFd,
	const ListenerRuntime& runtime)
{
	std::pair<ListenerRuntimeMap::iterator, bool> inserted =
		listenerRuntimes_.insert(std::make_pair(listenFd, runtime));

	if (!inserted.second)
		throw std::runtime_error("duplicate listening socket descriptor");

	return (inserted.first);
}

/**
 * @brief Creates and registers the epoll context for a listening socket.
 *
 * @param listenFd Listening socket descriptor monitored by the context.
 * @param runtime Stable routing metadata associated with the socket.
 *
 * @throws std::exception If allocation or epoll registration fails.
 */
void core::Server::registerListenerContext(
	int listenFd,
	ListenerRuntime& runtime)
{
	ListenerContext* context = new ListenerContext(listenFd, &runtime);

	try
	{
		context->updateEvents(EPOLLIN | EPOLLERR);
		ownedCtx_.push_back(context);
	}
	catch (...)
	{
		delete context;
		throw ;
	}
}
