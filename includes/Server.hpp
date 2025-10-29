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


// ! IMPORTANT REFACTORING NOTE ! //
// TODO: Move hpp files to their corresponding folders instead of putting everything in includes/

// ========= namespace http =========

namespace http {

	class Server
	{
		private:
			std::string	configFile_;

			// ===== Helper methods (implementation in Server.cpp) =====
			int		createListeningSocket(int port);
			void	serveLoop(int server_fd, int port);
			void	acceptConnections(int server_fd, fd_set &master, int &max_fd, std::vector<int> &clients);
			void	handleClients(fd_set &master, fd_set &readfds, std::vector<int> &clients);
			void	closeAll(int server_fd, fd_set &master, std::vector<int> &clients);

		public:
			// ? Do we need rule of three here?
			// ========= Constructors & Destructor =========

			Server(const std::string &configFile);
			~Server();

			// ========= Methods =========
			
			void	run();
	};
}

#endif
