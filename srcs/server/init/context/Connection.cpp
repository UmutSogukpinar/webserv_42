#include <cstddef>

#include "server/context/ASocketContext.hpp"


// ============= Ctor & Dtor =============

Connection::Connection() : clientFd(-1), listener(NULL), server(NULL) {}

Connection::Connection(int clientFd, http::ListenerRuntime* listener, cfg::Server* server)
	: clientFd(clientFd), listener(listener), server(server) {}

Connection::~Connection() {}

