#include "../../includes/cfg/directives/Location.hpp"
#include <fstream>
#include <sstream>

// ============ Extern global logs ===========

extern std::ofstream g_accessLog;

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

const std::string& cfg::Location::getCgiPass() const
{
    return (cgiPass_);
}

const std::string& cfg::Location::getCgiScript() const
{
    return (cgiScript_);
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

void cfg::Location::setRedirectCode(int code)
{
	redirectCode_ = code;
}

// =========================== Adders ===========================

void cfg::Location::addAcceptedMethod(const std::string& method)
{
    static const char* validMethods[] = {
        "GET", "POST", "DELETE", "PUT", "HEAD", "OPTIONS"
    };
    static const size_t numMethods = sizeof(validMethods) / sizeof(validMethods[0]);

    bool isValid = false;
    for (size_t i = 0; i < numMethods; ++i)
    {
        if (method == validMethods[i])
        {
            isValid = true;
            break;
        }
    }

    if (!isValid)
    {
        std::ostringstream oss;
        oss << "invalid method \"" << method << "\" in accepted_methods directive";
        throw std::runtime_error(oss.str());
    }

    acceptedMethods_.push_back(method);
}


// ============================ Methods ============================

void cfg::Location::debugPrint() const
{
    g_accessLog << "  Location {\n";

    g_accessLog << "    path: " << path_ << "\n";

    g_accessLog << "    root: " << root_ << "\n";

    g_accessLog << "    index: ";
    for (std::vector<std::string>::const_iterator it = indexes_.begin();
         it != indexes_.end(); ++it)
    {
        g_accessLog << *it << " ";
    }
    g_accessLog << "\n";

    g_accessLog << "    accepted_methods: ";
    for (std::vector<std::string>::const_iterator it = acceptedMethods_.begin();
         it != acceptedMethods_.end(); ++it)
    {
        g_accessLog << *it << " ";
    }
    g_accessLog << "\n";

    if (!cgiPass_.empty())
        g_accessLog << "    cgi_pass: " << cgiPass_ << "\n";

    if (!cgiScript_.empty())
        g_accessLog << "    cgi_script: " << cgiScript_ << "\n";

    if (!uploadPath_.empty())
        g_accessLog << "    upload_path: " << uploadPath_ << "\n";

    if (hasRedirect_)
        g_accessLog << "    redirect_url: " << redirectUrl_ << "\n";

    g_accessLog << "    error_pages: ";
    for (std::map<uint16_t, std::string>::const_iterator it = errorPages_.begin();
         it != errorPages_.end(); ++it)
    {
        g_accessLog << it->first << " -> " << it->second << " ";
    }
    g_accessLog << "\n";

    g_accessLog << "    autoindex: " << (autoindex_ ? "on" : "off") << "\n";
    g_accessLog << "    upload_enabled: " << (uploadEnabled_ ? "on" : "off") << "\n";

    g_accessLog << "  }\n";
}
