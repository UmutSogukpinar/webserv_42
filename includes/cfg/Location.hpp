#ifndef LOCATION_HPP
# define LOCATION_HPP

// ========= Includes =========

# include "string"
# include "map"
# include "vector"

// ========= Defines =========

# define DEFAULT_LOCATION_PATH "/"

class Location
{
    private:

        std::string path_;
        std::map<std::string, std::vector<std::string>> directives_;

    public:

        // ========= Constructors & Destructor =========
        Location();
        ~Location();
        Location(const std::string& path);


        // ============= Getters =============

        const std::string& getPath() const;
        const std::map<std::string, std::vector<std::string>>& getDirectives() const;


        // ============= Methods =============

        void addDirective(const std::string& key, const std::vector<std::string>& values);

};

#endif