#include "Location.hpp"

// ================== Constructors & Destructor ==================

cfg::Location::Location()
    : autoindex_(false),
      uploadEnabled_(false),
      hasRedirect_(false)
{}

cfg::Location::Location(const std::string& path)
    : path_(path),
      autoindex_(false),
      uploadEnabled_(false),
      hasRedirect_(false)
{}

cfg::Location::~Location() {}


// ========================== Getters ===========================

const std::string& cfg::Location::getPath() const
{
    return (path_);
}

const std::string& cfg::Location::getRoot() const
{
    return (root_);
}

const std::vector<std::string>& cfg::Location::getIndexes() const
{
    return (indexes_);
}

const std::string& cfg::Location::getUploadPath() const
{
    return (uploadPath_);
}

const std::string& cfg::Location::getRedirectUrl() const
{
    return (redirectUrl_);
}

const std::vector<std::string>& cfg::Location::getAcceptedMethods() const
{
    return (acceptedMethods_);
}

const std::map<uint16_t, std::string>& cfg::Location::getErrorPages() const
{
    return (errorPages_);
}

const std::string& cfg::Location::getCgiPass() const
{
    return (cgiPass_);
}

const std::string& cfg::Location::getCgiScript() const
{
    return (cgiScript_);
}

bool cfg::Location::isAutoindex() const
{
    return (autoindex_);
}

bool cfg::Location::hasRedirect() const
{
    return (hasRedirect_);
}

bool cfg::Location::isUploadEnabled() const
{
    return (uploadEnabled_);
}


// ========================== Setters ===========================

void cfg::Location::setPath(const std::string& path)
{
    path_ = path;
}

void cfg::Location::setRoot(const std::string& root)
{
    root_ = root;
}

void cfg::Location::setIndexes(const std::vector<std::string>& indexes)
{
    indexes_ = indexes;
}

void cfg::Location::setCgiPass(const std::string& cgiPass)
{
    cgiPass_ = cgiPass;
}

void cfg::Location::setCgiScript(const std::string& cgiScript)
{
    cgiScript_ = cgiScript;
}

void cfg::Location::setUploadPath(const std::string& uploadPath)
{
    uploadPath_ = uploadPath;
}

void cfg::Location::setRedirectUrl(const std::string& redirectUrl)
{
    redirectUrl_ = redirectUrl;
}

void cfg::Location::setHasRedirect(bool hasRedirect)
{
    hasRedirect_ = hasRedirect;
}

void cfg::Location::setAutoindex(bool autoindex)
{
    autoindex_ = autoindex;
}

void cfg::Location::setUploadEnabled(bool enabled)
{
    uploadEnabled_ = enabled;
}

void cfg::Location::setIndexes(const std::vector<std::string>& indexes)
{
    indexes_ = indexes;
}

// =========================== Adders ===========================

void cfg::Location::addAcceptedMethod(const std::string& method)
{
    acceptedMethods_.push_back(method);
}

void cfg::Location::addErrorPage(uint16_t code, const std::string& path)
{
    errorPages_[code] = path;
}


// ============================ Methods ============================

