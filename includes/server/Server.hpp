#ifndef CORE_SERVER_HPP
# define CORE_SERVER_HPP

// ====== Standard Library Includes ======
# include <csignal>
# include <deque>
# include <utility>

// ====== Custom includes ======
# include "../config/Config.hpp"
# include "context/ASocketContext.hpp"

# define MAX_EVENTS 1024

extern volatile sig_atomic_t g_running;

namespace core {

	class ListenerRuntime
	{
		private:
			int listenFd_;
			cfg::Server* defaultServer_;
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
			std::map<int, ListenerRuntime> fdToListener_;
			std::deque<std::pair<ASocketContext*, uint32_t> > readyQueue_;

		public:
			// ===== Constructors / Destructors =====

			Server(const cfg::Config &config);
			~Server();

			// ========== Methods ==========

			void	run();

		private: 

			// ========== Methods ==========

	            std::map<cfg::ListenDirective, ListenerRuntime>
				buildListenerGroupsFromConfig();
	            void setupListeningSockets(
					std::map<cfg::ListenDirective, ListenerRuntime>&
					listenerGroups
				);
            int  createListeningSocket(const std::string& ip, uint16_t port);

            void registerListenSockets();
            void serveLoop();
			void handleReadyContext(ASocketContext* ctx, uint32_t events);
			void enqueueContext(ASocketContext* ctx, uint32_t events);
			void processReadyQueue();
			bool isListenerContext(ASocketContext* ctx) const;

	};
}

// ==================== Util Functions ====================

void setNonBlocking(int fd);


#endif
