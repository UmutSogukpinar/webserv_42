#ifndef CFG_SERVER_HPP
# define CFG_SERVER_HPP

# include "string"
# include "vector"
# include "map"


// Forward declaration
class Location;

// ========= namespace cfg =========

namespace cfg {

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

            int listenPort_;
            std::string serverName_;
            std::map<std::string, std::vector<std::string>> directives_;
            std::vector<Location> locations_;

        public:

            // ========= Constructors & Destructor =========

            Server();
            ~Server();


            // ============= Getters =============
            
            int getListenPort() const;
            const std::string& getServerName() const;
            const std::vector<Location>& getLocations() const;


            // ============= Methods =============

            void addDirective(const std::string& key, const std::vector<std::string>& values);
            void addLocation(const Location& location);

    };

} 
#endif
