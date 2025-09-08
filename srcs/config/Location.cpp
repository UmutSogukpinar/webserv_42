# include "Location.hpp"

// ================== Constructors & Destructor ==================

Location::Location() : path_(DEFAULT_LOCATION_PATH) {}

Location::~Location() {}

Location::Location(const std::string& path) : path_(path) {}


// ========================== Getters ===========================


const std::string& Location::getPath() const
{
    return (path_);
}

const std::map<std::string, std::vector<std::string> >& Location::getDirectives() const
{
    return (directives_);
}


// =========================== Methods ===========================

void Location::addDirective(const std::string& key, const std::vector<std::string>& values)
{
    directives_[key] = values;
}
