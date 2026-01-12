#include <sstream>
#include <fstream>

#include "utils.hpp"
#include "../../../includes/config/directives/Location.hpp"
#include "../../../includes/config/directives/Server.hpp"


// Global Variable

extern std::ofstream g_accessLog;

// ===== Constructors / Destructor =====

cfg::Location::Location()
    : server_(NULL),
    hasRedirect_(false),
    uploadEnabled_(false)
{}


cfg::Location::Location(
    const ConfigValue<std::string>& path, 
    const cfg::Server * const server
)
    : path_(path),
    server_(server),  
    hasRedirect_(false),
    uploadEnabled_(false)
{}


cfg::Location::~Location()
{}


// ===== Getters =====

const ConfigValue<std::string>& cfg::Location::getPath() const
{
    return (path_);
}


const ConfigValue<std::string>& cfg::Location::getUploadPath() const
{
    return (uploadPath_);
}


const ConfigValue<std::string>& cfg::Location::getRedirectUrl() const
{
    return (redirectUrl_);
}


const ConfigValue<std::string>& cfg::Location::getCgiPass() const
{
    return (cgiPass_);
}


const ConfigValue<std::string>& cfg::Location::getCgiScript() const
{
    return (cgiScript_);
}


const ConfigValue<int>& cfg::Location::getRedirectCode() const
{
    return (redirectCode_);
}


const std::vector<ConfigValue<std::string> >&
cfg::Location::getAcceptedMethods() const
{
    return (acceptedMethods_);
}


// ===== Setters =====

void cfg::Location::setPath(const ConfigValue<std::string>& path)
{
    path_ = path;
}


void cfg::Location::setUploadPath(const ConfigValue<std::string>& path)
{
    uploadPath_ = path;
}


void cfg::Location::setRedirectUrl(const ConfigValue<std::string>& url)
{
    redirectUrl_ = url;
    hasRedirect_ = true;
}


void cfg::Location::setCgiPass(const ConfigValue<std::string>& pass)
{
    cgiPass_ = pass;
}


void cfg::Location::setCgiScript(const ConfigValue<std::string>& script)
{
    cgiScript_ = script;
}


void cfg::Location::setRedirectCode(const ConfigValue<int>& code)
{
    redirectCode_ = code;
}


void cfg::Location::setUploadEnabled(bool enabled)
{
    uploadEnabled_ = enabled;
}

// ===== Adders =====

/**
 * @brief Checks whether a given string is a supported HTTP method.
 *
 * @param m (std::string): The HTTP method name to validate.
 *
 * @return (bool): true if the method is supported, false otherwise.
 */
static bool isValidHttpMethod(const std::string& m)
{
    static const char* valid[] = {
        "GET", "POST", "DELETE", "PUT", "HEAD", "OPTIONS"
    };

    for (size_t i = 0; i < sizeof(valid) / sizeof(valid[0]); ++i)
    {
        if (m == valid[i])
            return (true);
    }
    return (false);
}


/**
 * @brief Adds an allowed HTTP method to the location configuration.
 *
 * @param method (ConfigValue<string>): The HTTP method to add, including its source location.
 *
 * @throws std::runtime_error If the method is not a supported HTTP method.
 */
void cfg::Location::addAcceptedMethod(const ConfigValue<std::string>& method)
{
    if (!isValidHttpMethod(method.getValue()))
    {
        std::ostringstream oss;
        oss << "invalid method " << quote(method.getValue());
        throw std::runtime_error(oss.str());
    }

    acceptedMethods_.push_back(method);
}


// ===== Debug =====

void cfg::Location::debugPrint() const
{
    g_accessLog << "  Location {\n";

    g_accessLog << "    path: "
                << (path_.getValue().empty() ? "<empty>" : path_.getValue())
                << "\n";

    g_accessLog << "    root: "
                << (root_.getValue().empty() ? "<empty>" : root_.getValue())
                << "\n";

    g_accessLog << "    index: ";
    if (indexes_.empty())
        g_accessLog << "<empty>";
    else
        for (size_t i = 0; i < indexes_.size(); ++i)
            g_accessLog << indexes_[i].getValue() << " ";
    g_accessLog << "\n";

    g_accessLog << "    accepted_methods: ";
    if (acceptedMethods_.empty())
        g_accessLog << "<empty>";
    else
        for (size_t i = 0; i < acceptedMethods_.size(); ++i)
            g_accessLog << acceptedMethods_[i].getValue() << " ";
    g_accessLog << "\n";

    g_accessLog << "    upload_path: "
                << (uploadPath_.getValue().empty()
                        ? "<empty>"
                        : uploadPath_.getValue())
                << "\n";

    g_accessLog << "    cgi_script: "
                << (cgiScript_.getValue().empty()
                        ? "<empty>"
                        : cgiScript_.getValue())
                << "\n";

    g_accessLog << "    cgi_pass: "
                << (cgiPass_.getValue().empty()
                        ? "<empty>"
                        : cgiPass_.getValue())
                << "\n";

    g_accessLog << "    redirect_url: "
                << (redirectUrl_.getValue().empty()
                        ? "<empty>"
                        : redirectUrl_.getValue())
                << "\n";

    g_accessLog << "    redirect_code: "
                << redirectCode_.getValue()
                << "\n";

    g_accessLog << "    autoindex: "
                << (autoIndex_.getValue() ? "on" : "off")
                << "\n";

    g_accessLog << "    upload_enabled: "
                << (uploadEnabled_ ? "true" : "false")
                << "\n";

    g_accessLog << "    has_redirect: "
                << (hasRedirect_ ? "true" : "false")
                << "\n";

    g_accessLog << "  }\n";
}

