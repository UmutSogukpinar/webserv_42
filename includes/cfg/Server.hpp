#ifndef CFG_SERVER_HPP
# define CFG_SERVER_HPP

// ========= Includes =========
# include <string>
# include <vector>
# include <map>
# include <stdint.h>

# include "cfg/Location.hpp"

// ========= Typedefs =========
typedef uint16_t t_status_code;

// ========= Namespace cfg =========
namespace cfg
{
    // ========= Defines =========
    # ifndef DEFAULT_PORT
    #  define DEFAULT_PORT 80
    # endif

    # ifndef DEFAULT_SERVER_NAME
    #  define DEFAULT_SERVER_NAME "localhost"
    # endif

    class Server
    {
        private:
            // ===== Attributes =====
            std::vector<std::pair<std::string, uint16_t> > listen_;
            std::vector<std::string> serverNames_;
            std::string root_;
            std::vector<std::string> indexes_;
            std::size_t clientMaxBodySize_;
            std::map<t_status_code, std::string> errorPages_;
            std::vector<cfg::Location> locations_;
            std::map<std::string, std::vector<std::string> > directives_;

        public:
            // ========= Constructors & Destructor =========
            Server();
            ~Server();

            // ============= Getters =============
            const std::vector<std::pair<std::string, uint16_t> >& getListen() const;
            const std::vector<std::string>& getServerNames() const;
            const std::vector<cfg::Location>& getLocations() const;
            const std::string& getRoot() const;
            const std::vector<std::string>& getIndexes() const;
            std::size_t getClientMaxBodySize() const;
            const std::map<uint16_t, std::string>& getErrorPages() const;

            // ============ Setters =============
            void setServerNames(const std::vector<std::string>& names);
            void setRoot(const std::string& root);
            void setIndexes(const std::vector<std::string>& files);
            void setClientMaxBodySize(std::size_t size);

            // ============ Adders =============
            void addListen(const std::string& ip, uint16_t port);
            void addErrorPage(uint16_t code, const std::string& path);
            void addLocation(const cfg::Location& location);
            void addDirective(const std::string& key, const std::vector<std::string>& values);

            // ============= Debug =============
            void debugPrint() const;
    };
}

#endif
