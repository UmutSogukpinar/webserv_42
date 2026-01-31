#ifndef SERVER_HPP
# define SERVER_HPP

// Standard Library Includes
# include <string>
# include <set>
# include <iostream>
# include <sstream>
# include <cstring>
# include <cerrno>
# include <csignal>

// System Includes
# include <sys/select.h>
# include <sys/socket.h>
# include <netinet/in.h>
# include <sys/types.h>
# include <arpa/inet.h>
# include <unistd.h>
# include <fcntl.h>

// ===== Custom includes =====
# include "config/Config.hpp"

// ======= Server & epoll constants =======

# define INVALID_EPFD -1
# define INVALID_FD -1

# define MAX_EVENTS 1024

extern volatile sig_atomic_t g_running;

// * ========= namespace http =========

namespace http {

	class Server
	{
		private:
			const cfg::Config&	config_;
			std::set<int>	listenSockets_;
			int					epfd_;

		public:
			// ===== Constructors / Destructors =====

			Server(const cfg::Config &config);
			~Server();

			// ========== Methods ==========

			void	run();

		private: 

			// ========== Methods ==========

			std::set<int> setupListeningSockets();
			std::vector<cfg::ListenDirective> collectListensFromConfig() const;
			int createListeningSocket(const std::string& ip, uint16_t port);
			void setNonBlocking(int fd);

			void register_listen_sockets();
			bool isListenSocket(int fd);

			void	serveLoop();
			void	handleNewConnection(int fd);
			
			

	};
}

#endif
