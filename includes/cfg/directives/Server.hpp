#ifndef CFG_SERVER_HPP
# define CFG_SERVER_HPP

// ========= Includes =========
# include <string>
# include <vector>
# include <map>
# include <stdint.h>

# include "cfg/directives/Location.hpp"
# include "ADirectiveBlock.hpp"

// ========= Namespace cfg =========
namespace cfg
{

    class Server : public ADirectiveBlocks
    {
        private:

            // ===== Attributes =====
    
            std::vector<std::pair<std::string, uint16_t> > listen_;
            std::vector<std::string> serverNames_;
            std::vector<cfg::Location> locations_;
            std::size_t clientMaxBodySize_;

        public:

            // ========= Constructors & Destructor =========

            Server();
            ~Server();

            // ============= Getters =============

            const std::vector<std::pair<std::string, uint16_t> >& getListen() const;
            const std::vector<std::string>& getServerNames() const;
            const std::vector<cfg::Location>& getLocations() const;
            std::size_t getClientMaxBodySize() const;

            // ============ Setters =============

            void setServerNames(const std::vector<std::string>& names);
            void setClientMaxBodySize(std::size_t size);

            // ============ Adders =============

            void addListen(const std::string& ip, uint16_t port);
            void addLocation(const cfg::Location& location);

            // ============= Debug =============
    
            void debugPrint() const;
    };
}

#endif
