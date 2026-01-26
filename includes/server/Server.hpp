#ifndef SERVER_HPP
# define SERVER_HPP

// Standard Library Includes
# include <string>
# include <vector>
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

// Local includes
# include "config/Config.hpp"

// TODO: Move hpp files to their corresponding folders instead of putting everything in includes/

// ========= namespace http =========

namespace http {

	class Server
	{
		private:
			const cfg::Config&	config_;
			std::vector<int>	sockets_;

		public:
			// ===== Constructors / Destructors =====

			Server(const cfg::Config &config);
			~Server();

			// ========== Methods ==========

			void	run();

		private: 

			// ========== Methods ==========

			std::vector<int> setupListeningSockets();
			std::vector<cfg::ListenDirective> collectListensFromConfig() const;
			int createListeningSocket(const std::string& ip, uint16_t port);
			void setNonBlocking(int fd);

			int		createListeningSocket(int port);
			void	serveLoop(int server_fd, int port);
			void	acceptConnections(int server_fd, fd_set &master, int &max_fd, std::vector<int> &clients);
			void	handleClients(fd_set &master, fd_set &readfds, std::vector<int> &clients);
			void	closeAll(int server_fd, fd_set &master, std::vector<int> &clients);
	};
}

#endif
