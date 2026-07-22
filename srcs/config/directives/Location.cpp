// ======= Built-in includes =======
#include <sstream>
#include <fstream>

// ======= Custom includes =======
#include "../../../includes/utils/utils.hpp"
#include "../../../includes/config/directives/Location.hpp"
#include "../../../includes/config/directives/Server.hpp"
#include "../../../includes/config/exceptions/ConfigLocationError.hpp"

// ========== Constructors / Destructor ==========

cfg::Location::Location()
    : uploadEnabled_(false),
    hasRedirectUrl_(false),
    hasReturn_(false),
	hasCgiPass_(false)
{}

cfg::Location::Location(
    const ConfigValue<std::string>& path,
	const SourceLocation & srcLoc
)
    : path_(path),
	srcLoc_(srcLoc),
    uploadEnabled_(false),
    hasRedirectUrl_(false),
    hasReturn_(false),
	hasCgiPass_(false)
{}

cfg::Location::~Location() {}

// '==' overload
bool cfg::Location::operator==(const Location & other) const
{
    return (path_.getValue() == other.getPath().getValue());
}

// =============== Getters ===============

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

const ConfigValue<std::string>& cfg::Location::getCgiPassExtension() const
{
    return (cgiPassExtension_);
}

const ConfigValue<int>& cfg::Location::getRedirectCode() const
{
    return (returnCode_);
}

const ConfigValue<std::set<std::string> >&
cfg::Location::getAcceptedMethods() const
{
    return (acceptedMethods_);
}

const std::vector<ConfigValue<std::string> >&
cfg::Location::getCgiExtensions() const
{
    return (cgiExtensions_);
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
	return (!cgiExtensions_.empty());
}

bool cfg::Location::doesNotHaveCgi() const
{
	return (!hasCgiPass_ && cgiExtensions_.empty());
}

bool cfg::Location::isUploadEnabled() const
{
    return (uploadEnabled_);
}

// ==================== Setters ====================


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
}

void cfg::Location::setCgiPass(const ConfigValue<std::string>& pass)
{
    cgiPass_ = pass;
}

void cfg::Location::setCgiPassExtension(
    const ConfigValue<std::string>& extension
)
{
    cgiPassExtension_ = extension;
}


void cfg::Location::setReturnCode(const ConfigValue<int>& code)
{
    returnCode_ = code;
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

void cfg::Location::setHasRedirectUrl(bool doesHaveRedirectUrl)
{
    hasRedirectUrl_ = doesHaveRedirectUrl;
}

// ==================== Adders ====================

/**
 * @brief Adds an allowed HTTP method to the location configuration.
 *
 * @param method (ConfigValue<string>): The HTTP method to add, including its source location.
 *
 * @throws std::runtime_error If the method is not a supported HTTP method.
 */
void cfg::Location::addAcceptedMethod(const std::string& method)
{
    if (!isValidHttpMethod(method))
    {
        std::ostringstream oss;
        oss << "invalid method " << quote(method);
        throw std::runtime_error(oss.str());
    }

    acceptedMethods_.getNonConstantValue().insert(method);
}

void cfg::Location::addCgiExtension(const ConfigValue<std::string>& extension)
{
    if (extension.getValue().empty())
    {
        std::ostringstream oss;
        oss << "invalid CGI extension (empty string)";
        throw std::runtime_error(oss.str());
    }

    cgiExtensions_.push_back(extension);
}

// ==================== Setting Defaults ====================

void cfg::Location::setDefaults()
{
    setDefaultAllowedMethods();
}

// ==================== Cascade ====================

/**
 * Inherit unset directives from the parent server configuration.
 *
 * For each directive, if it is not explicitly set in this Location,
 * inherit the value from the given Server instance.
 *
 * @param server (const cfg::Server &): The parent Server configuration to inherit from.
 */
void cfg::Location::cascade(const cfg::Server & server)
{
    if (!isRootSet_ && server.getIsRootSet())
        setRoot(server.getRoot());

    if (!isAutoIndexSet_ && server.getIsAutoIndexSet())
        setAutoIndex(server.getAutoIndex());

    if (indexes_.empty() && !server.getIndexes().empty())
        indexes_ = server.getIndexes();

    if (errorPages_.empty() && !server.getErrorPages().empty())
        errorPages_ = server.getErrorPages();
}

// ==================== utils of setDefaults ====================

void cfg::Location::setDefaultAllowedMethods()
{
    if (!acceptedMethods_.getValue().empty())
        return ;

    static const char* const DEFAULT_METHODS[] = {
        METHOD_GET,
    };

    static const size_t DEFAULT_METHOD_COUNT =
        sizeof(DEFAULT_METHODS) / sizeof(DEFAULT_METHODS[0]);

    for (size_t i = 0; i < DEFAULT_METHOD_COUNT; ++i)
    {
        acceptedMethods_.getNonConstantValue().insert(DEFAULT_METHODS[i]);
    }
}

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
    {
        g_accessLog << "<empty>";
    }
    else
    {
        for (size_t i = 0; i < indexes_.size(); ++i)
        {
            g_accessLog << indexes_[i].getValue() << " ";
        }
    }
    g_accessLog << "\n";

    g_accessLog << "    accepted_methods: ";
    const std::set<std::string>& acceptedMethods = acceptedMethods_.getValue();

    if (acceptedMethods.empty())
    {
        g_accessLog << "<empty>";
    }
    else
    {
        for (std::set<std::string>::const_iterator it = acceptedMethods.begin();
             it != acceptedMethods.end(); ++it)
        {
            g_accessLog << *it << " ";
        }
    }
    g_accessLog << "\n";

    g_accessLog << "    upload_path: "
                << (uploadPath_.getValue().empty()
                        ? "<empty>"
                        : uploadPath_.getValue())
                << "\n";

    g_accessLog << "    cgi_pass: "
                << (cgiPass_.getValue().empty()
                        ? "<empty>"
                        : cgiPass_.getValue())
                << "\n";

    g_accessLog << "    cgi_pass_extension: "
                << (cgiPassExtension_.getValue().empty()
                        ? "<empty>"
                        : cgiPassExtension_.getValue())
                << "\n";

    g_accessLog << "    redirect_url: "
                << (redirectUrl_.getValue().empty()
                        ? "<empty>"
                        : redirectUrl_.getValue())
                << "\n";

    g_accessLog << "    redirect_code: "
                << returnCode_.getValue()
                << "\n";

    g_accessLog << "    autoindex: "
                << (autoIndex_.getValue() ? "on" : "off")
                << "\n";

    g_accessLog << "    upload_enabled: "
                << (uploadEnabled_ ? "true" : "false")
                << "\n";

    g_accessLog << "  }\n";
}
