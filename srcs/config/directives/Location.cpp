#include <sstream>
#include <fstream>
#include <set>

#include "utils.hpp"
#include "../../../includes/config/directives/Location.hpp"
#include "../../../includes/config/directives/Server.hpp"
#include "../../../includes/config/exceptions/ConfigLocationError.hpp"

// Global Variable

extern std::ofstream g_accessLog;

// ===== Constructors / Destructor =====

cfg::Location::Location()
    : hasRedirect_(false),
    uploadEnabled_(false),
    hasReturn_(false),
	hasCgiPass_(false),
	hasCgiScript_(false)
{}

cfg::Location::Location(
    const ConfigValue<std::string>& path,
	const SourceLocation & srcLoc
)
    : path_(path),
	srcLoc_(srcLoc),
    hasRedirect_(false),
    uploadEnabled_(false),
    hasReturn_(false),
	hasCgiPass_(false),
	hasCgiScript_(false)
{}

cfg::Location::~Location() {}

// ========== Getters ==========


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

const SourceLocation & cfg::Location::getSrcLoc() const
{
	return (srcLoc_);
}

bool cfg::Location::doesHaveReturn() const
{
    return (hasReturn_);
}

bool cfg::Location::doesHaveCgi() const
{
	return (hasCgiPass_ && hasCgiScript_);
}

bool cfg::Location::doesNotHaveCgi() const
{
	return (!hasCgiPass_ && !hasCgiScript_);
}

// ========== Setters ==========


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

void cfg::Location::setHasReturn(bool doesHaveReturn)
{
    hasReturn_ = doesHaveReturn;
}

void cfg::Location::setHasCgiPass(bool doesHaveCgiPass)
{
	hasCgiPass_ = doesHaveCgiPass;
}

void cfg::Location::setHasCgiScript(bool doesHaveScript)
{
	hasCgiScript_ = doesHaveScript;
}

// ========== Adders ==========

/**
 * @brief Checks whether a given string is a supported HTTP method.
 *
 * @param method (std::string): The HTTP method name to validate.
 *
 * @return (bool): true if the method is supported, false otherwise.
 */
static bool isValidHttpMethod(const std::string& method)
{
    static const char* valid[] = {
        "GET", "POST", "DELETE"
    };

    for (size_t i = 0; i < sizeof(valid) / sizeof(valid[0]); ++i)
    {
        if (method == valid[i])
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

/**
 * Inherit unset directives from the parent server configuration.
 *
 * For each directive, if it is not explicitly set in this Location,
 * inherit the value from the given Server instance.
 *
 * @param server (const cfg::Server &): The parent Server configuration to inherit from.
 */
void cfg::Location::resolveDirectives(const cfg::Server & server)
{
    // Inherit root path
    if (!isRootSet_ && server.getIsRootSet())
        setRoot(server.getRoot());

    // Inherit autoindex
    if (!isAutoIndexSet_ && server.getIsAutoIndexSet())
        setAutoIndex(server.getAutoIndex());

    // Inherit indexes
    if (indexes_.empty() && !server.getIndexes().empty())
        indexes_ = server.getIndexes();

    // Inherit error pages
    if (errorPages_.empty() && !server.getErrorPages().empty())
        errorPages_ = server.getErrorPages();
}

// ========== Validation ==========

/**
 * Validates the configuration settings of this Location instance.
 *
 * Checks include:
 *  - Path is not empty and starts with a '/'.
 *  - 'return' directive is not used together with 'root' or 'index'.
 *  - If HTTP methods are specified, validates them.
 *  - Placeholders for future validation of CGI, root, and index directives.
 *
 * Throws ConfigLocationError if any validation rule is violated.
 */
void cfg::Location::validate(const SourceLocation & srcLoc) const
{
    std::string path = path_.getValue();

    if (path.empty())
        throw ConfigLocationError("location path cannot be empty", path_.getLocation());

    if (path[0] != '/')
        throw ConfigLocationError("location path must start with '/'", path_.getLocation());

    if (!acceptedMethods_.empty())
	{
        validateMethods();
	}

	validateCgi(srcLoc);
}

/**
 * Validates the HTTP methods specified in the location configuration.
 *
 * Throws ConfigLocationError on validation failure.
 */
void cfg::Location::validateMethods() const
{
    if (acceptedMethods_.empty())
        throw ConfigLocationError("methods directive cannot be empty");

    std::set<std::string> seen;
    std::vector<ConfigValue<std::string> >::const_iterator cfgValueMethod = acceptedMethods_.begin();

    for (; cfgValueMethod != acceptedMethods_.end(); ++cfgValueMethod)
    {
        const std::string& method = cfgValueMethod->getValue();

        if (!isValidHttpMethod(method))
        {
            throw ConfigLocationError(
                "invalid HTTP method: " + method,
                cfgValueMethod->getLocation()
            );
        }

        if (seen.count(method))
        {
            throw ConfigLocationError(
                "duplicate HTTP method: " + method,
                cfgValueMethod->getLocation()
            );
        }

        seen.insert(method);
    }
}

/**
 * Validates the logical completeness of CGI-related directives
 * within a location configuration.
 *
 * @param srcLoc Source location used for error reporting.
 *
 * @throws ConfigLocationError if the CGI configuration is incomplete
 *         or ambiguous.
 */
void cfg::Location::validateCgi(const SourceLocation & srcLoc) const
{
	if (!doesHaveCgi() && !doesNotHaveCgi())
	{
		throw ConfigLocationError(
			"lack of cgi directives", 
			srcLoc
		);
	}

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
