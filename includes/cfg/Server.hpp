#ifndef CFG_SERVER_HPP
# define CFG_SERVER_HPP

// ========= Includes =========

# include <string>
# include <vector>
# include <map>
# include <cstdint>

// ========= namespace cfg =========

namespace cfg
{

    // Forward declaration
    class Location;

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
            std::vector<cfg::Location> locations_;
            std::map<uint16_t, std::string> errorPages_;
            std::string serverName_;
            std::string index_;
            std::string root_;
            std::size_t clientMaxBodySize_;

        public:

            // ========= Constructors & Destructor =========

            Server();
            ~Server();


            // ============= Getters =============
            
            const std::string& getServerName() const;
            const std::vector<cfg::Location>& getLocations() const;
            const std::string& getRoot() const;
            const std::string& getIndex() const;
            std::size_t getClientMaxBodySize() const;
            const std::map<uint16_t, std::string>& getErrorPages() const;
            const std::vector<std::pair<std::string, uint16_t> >& getListen() const;

            // ============ Setters =============

            void setServerName(const std::string& serverName);
            void setRoot(const std::string& root);
            void setIndex(const std::string& index);
            void setClientMaxBodySize(std::size_t size);


            // ============ Adders =============

            void addListen(const std::string& ip, uint16_t port);
            void addErrorPage(uint16_t code, const std::string& path);
            void addLocation(const cfg::Location& location);

            // ============= Methods =============

            

    };

} 
#endif
