#ifndef CORE_SERVER_HPP
# define CORE_SERVER_HPP

// ====== Standard Library Includes ======
# include <csignal>
# include <stdint.h>
# include <deque>
# include <map>
# include <utility>
# include <vector>

// ====== Custom includes ======
# include "../config/Config.hpp"

class ASocketContext;

extern volatile sig_atomic_t g_running;

namespace core {

	class ListenerRuntime
	{
		private:
			const cfg::Server* defaultServer_;
			std::vector<const cfg::Server*> servers_;

		public:

			// ======= Constructors / Destructors =====

			ListenerRuntime();
			~ListenerRuntime();

			// ======= Getters =====

			const cfg::Server* getDefaultServer() const;
			const std::vector<const cfg::Server*>& getServers() const;
			size_t getMaxBodySize() const;

			// ======= Setters =====

			void setDefaultServer(const cfg::Server* server);
			void addServer(const cfg::Server* server);
	};

	class Server
	{
		private:
			typedef std::map<
				cfg::ListenDirective,
				ListenerRuntime
			> ListenerGroups;
			typedef std::map<int, ListenerRuntime> ListenerRuntimeMap;

			int epfd_;
			const cfg::Config& config_;
			std::vector<ASocketContext*> ownedCtx_;
			ListenerRuntimeMap listenerRuntimes_;
			std::deque<std::pair<ASocketContext*, uint32_t> > readyQueue_;

		public:
			// ===== Constructors / Destructors =====

			Server(const cfg::Config &config);
			~Server();

			// ========== Methods ==========

			void	run();

		private: 

			// ========== Methods ==========

			ListenerGroups buildListenerGroups();
			void addServerListeners(
				ListenerGroups& listenerGroups,
				const cfg::Server& server
			);
			void initializeListeners(ListenerGroups& listenerGroups);
			void initializeListener(
				const cfg::ListenDirective& directive,
				const ListenerRuntime& runtime
			);
			ListenerRuntimeMap::iterator storeListenerRuntime(
				int listenFd,
				const ListenerRuntime& runtime
			);
			void registerListenerContext(
				int listenFd,
				ListenerRuntime& runtime
			);
            int  createListeningSocket(const std::string& ip, uint16_t port);

			void cleanup();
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
