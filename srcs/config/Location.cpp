# include "Location.hpp"

// ================== Constructors & Destructor ==================

cfg::Location::Location() {}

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

const std::string& cfg::Location::getIndex() const
{
    return (index_);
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

const std::map<std::string, std::string>& cfg::Location::getCgi() const
{
    return (cgi_);
}

int cfg::Location::getRedirectCode() const
{
    return (redirectCode_);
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

void cfg::Location::setIndex(const std::string& index)
{
    index_ = index;
}

void cfg::Location::setUploadPath(const std::string& uploadPath)
{
    uploadPath_ = uploadPath;
}

void cfg::Location::setRedirectUrl(const std::string& redirectUrl)
{
    redirectUrl_ = redirectUrl;
}

void cfg::Location::setRedirectCode(int code)
{
    redirectCode_ = code;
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

// =========================== Adders ===========================

void cfg::Location::addAcceptedMethod(const std::string& method)
{
    acceptedMethods_.push_back(method);
}

void cfg::Location::addCgi(const std::string& extension, const std::string& path)
{
    cgi_[extension] = path;
}

// ============================ Methods ============================
