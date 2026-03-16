#ifndef CORE_SERVER_HPP
# define CORE_SERVER_HPP

// Standard Library Includes
# include <string>
# include <map>
# include <vector>
# include <csignal>

// System Includes
# include <sys/socket.h>
# include <netinet/in.h>
# include <sys/types.h>
# include <arpa/inet.h>
# include <unistd.h>
# include <fcntl.h>

// Custom includes
# include "config/Config.hpp"
# include "server/context/ASocketContext.hpp"

// ======= Server & epoll constants =======

# define INVALID_EPFD -1
# define INVALID_FD -1

# define MAX_EVENTS 1024

extern volatile sig_atomic_t g_running;

namespace core {

	class ListenerRuntime
	{
		private:
			int listenFd_;
			cfg::Server * defaultServer_;
			std::map<std::string, cfg::Server*> nameMap_;
			std::vector<cfg::Server*> servers_;

		public:

			// ======= Constructors / Destructors =====

			ListenerRuntime(int listenFd, cfg::Server* defaultServer);
			ListenerRuntime();
			~ListenerRuntime();

			// ======= Getters =====

			int getListenFd() const;
			cfg::Server* getDefaultServer() const;
			const std::map<std::string, cfg::Server*>& getNameMap() const;
			const std::vector<cfg::Server*>& getServers() const;
			size_t getMaxBodySize() const;

			// ======= Setters =====

			void setDefaultServer(cfg::Server* server);
			void addServer(cfg::Server* server);
			void addServerName(const std::string& name, cfg::Server* server);
			void setListenFd(int listenFd);
	};

	class Server
	{
		private:

			int epfd_;
			const cfg::Config& config_;

			std::vector<ASocketContext*> ownedCtx_;

			std::map<int, ListenerRuntime*> fdToListener_;
			// ! perhaps to be removed 
			std::map<cfg::ListenDirective, ListenerRuntime> listeners_;

		public:
			// ===== Constructors / Destructors =====

			Server(const cfg::Config &config);
			~Server();

			// ========== Methods ==========

			void	run();

		private: 

			// ========== Methods ==========

            void buildListenerGroupsFromConfig();
            void setupListeningSockets();
            int  createListeningSocket(const std::string& ip, uint16_t port);

            void registerListenSockets();
            void serveLoop();

	};
}

// ==================== Util Functions ====================

void setNonBlocking(int fd);


#endif
