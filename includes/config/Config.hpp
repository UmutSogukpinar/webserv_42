#ifndef CONFIG_HPP
# define CONFIG_HPP

# include "vector"
# include "directives/Server.hpp"

namespace cfg
{
    class Config
    {
        private:

            std::vector<cfg::Server> servers_;

        public:

            // ========= Constructors & Destructor =========

            Config();
            ~Config();

            // ============= Getters =============

            const std::vector<cfg::Server>& getServers() const;

            // ============= Methods =============

            void addServer(const cfg::Server& server);
            void validate() const;
			void resolveDirectives();

            // ============= Debug =============
            void debugPrint() const;
    };
}


#endif