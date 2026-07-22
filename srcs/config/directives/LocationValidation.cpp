// ===== Built-in includes =====
#include <sys/stat.h>
#include <unistd.h>
#include <set>

// ===== Custom includes =====
#include "../../../includes/utils/utils.hpp"
#include "../../../includes/config/directives/Location.hpp"
#include "../../../includes/config/exceptions/ConfigLocationError.hpp"

static bool isSupportedRedirectCode(int code)
{
    return (
        code == HTTP_MOVED_PERMANENTLY ||
        code == HTTP_FOUND ||
        code == HTTP_SEE_OTHER ||
        code == HTTP_TEMPORARY_REDIRECT ||
        code == HTTP_PERMANENT_REDIRECT
    );
}

static bool containsControlCharacters(const std::string& value)
{
    for (std::string::size_type i = 0; i < value.size(); ++i)
    {
        const unsigned char c = static_cast<unsigned char>(value[i]);
        if (c < 32 || c == 127)
            return (true);
    }
    return (false);
}

/**
 * Validates the configuration settings of this Location instance.
 *
 * Checks include:
 *  - Path is not empty and starts with a '/'.
 *  - If HTTP methods are specified, validates them.
 *  - CGI, upload, and return directives are semantically valid.
 *
 * Throws ConfigLocationError if any validation rule is violated.
 */
void cfg::Location::validate(const SourceLocation & srcLoc)
{
    setDefaultAllowedMethods();

    std::string path = path_.getValue();

    if (path.empty())
        throw ConfigLocationError(
            "location path cannot be empty", 
            path_.getLocation()
        );

    if (path[0] != '/')
        throw ConfigLocationError(
            "location path must start with '/'",
            path_.getLocation()
        );

    validateCgi(srcLoc);
    validateMethods();	
    validateUploadPath();
    validateReturn();
}

/**
 * @brief Validates the semantic correctness of the `return` directive.
 *
 * @throws ConfigLocationError
 *         Thrown if the `return` directive configuration is invalid.
 *         The error contains precise source location information
 *         for diagnostics.
 */
void cfg::Location::validateReturn() const
{
	if (!hasReturn_) return;

	const int code = returnCode_.getValue();
    const bool isRedirect = isSupportedRedirectCode(code);

    if (!isRedirect)
    {
        throw ConfigLocationError(
            "unsupported status code in 'return' directive",
            returnCode_.getLocation()
        );
    }

	if (!hasRedirectUrl_)
	{
        throw ConfigLocationError(
            "return redirect requires a target",
            returnCode_.getLocation()
        );
	}

	const std::string& param = redirectUrl_.getValue();

	if (param.empty())
	{
		throw ConfigLocationError(
			"empty return parameter in 'return' directive",
			redirectUrl_.getLocation()
		);
	}

    if (containsControlCharacters(param))
    {
        throw ConfigLocationError(
            "invalid redirect target in 'return' directive",
            redirectUrl_.getLocation()
        );
    }

	// Redirect (3xx): validate URI shape.
	if (isRedirect)
	{
		if (param[0] != '/' && param.find("://") == std::string::npos)
		{
			throw ConfigLocationError(
				"invalid redirect URI '" + param + "' (must be absolute or start with '/')",
				redirectUrl_.getLocation()
			);
		}
	}
}

/**
 * @brief Validates the upload path configuration for this location
 *        at config-load time.
 *
 * This validation performs **semantic checks only** and does NOT
 * touch the filesystem.
 *
 * Validation rules:
 * - If uploads are disabled, validation is skipped.
 * - The `upload_path` directive must not be empty.
 *
 * @throws ConfigLocationError
 *         Thrown if the upload path configuration is semantically
 *         invalid. The error contains precise configuration location
 *         information for diagnostics.
 */
void cfg::Location::validateUploadPath() const
{
    if (!uploadEnabled_) return ;

    const std::string& path = uploadPath_.getValue();

    if (path.empty())
        throw ConfigLocationError(
            "upload_path cannot be empty",
            uploadPath_.getLocation()
        );

}

/**
 * Validates the HTTP methods specified in the location configuration.
 *
 * Throws ConfigLocationError on validation failure.
 */
void cfg::Location::validateMethods() const
{
    const std::set<std::string>& acceptedMethods = acceptedMethods_.getValue();

    if (acceptedMethods.empty())
        throw ConfigLocationError("methods directive cannot be empty");

    for (std::set<std::string>::const_iterator methodIt =
             acceptedMethods.begin();
         methodIt != acceptedMethods.end(); ++methodIt)
    {
        const std::string& method = *methodIt;

        if (!isValidHttpMethod(method))
            throw ConfigLocationError("invalid HTTP method: " + method);
    }
}

/**
 * @brief Validates the logical consistency of CGI directives in a location.
 *
 * @param srcLoc Source location used for accurate error reporting.
 *
 * @throws ConfigLocationError
 *         Thrown if CGI directives are missing, contradictory,
 *         or otherwise logically invalid.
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
    validateCgiConfiguration();
}

/**
 * @brief Validates CGI directives at config-load time (semantic checks only).
 *
 * Rules:
 * - If no cgi_pass is defined, skip.
 * - cgi_pass must be a non-empty absolute path (starts with '/').
 * - If cgi_script is defined, it must be a valid extension starting with '.'.
 *
 * @throws ConfigLocationError on invalid config.
 */
void cfg::Location::validateCgiConfiguration() const
{
    if (!hasCgiPass_) return ;

    const std::string& path = cgiPass_.getValue();

    if (path.empty())
        throw ConfigLocationError(
            "cgi_pass cannot be empty",
            cgiPass_.getLocation()
        );

    if (path[0] != '/')
        throw ConfigLocationError(
            "cgi_pass must be an absolute path",
            cgiPass_.getLocation()
        );

    const std::string& extension = cgiPassExtension_.getValue();
    bool extensionIsConfigured = false;
    std::vector<ConfigValue<std::string> >::const_iterator it =
        cgiExtensions_.begin();

    for (; it != cgiExtensions_.end(); ++it)
    {
        if (it->getValue() == extension)
        {
            extensionIsConfigured = true;
            break ;
        }
    }

    if (!extensionIsConfigured)
        throw ConfigLocationError(
            "cgi_pass extension must also be listed in cgi_ext",
            cgiPassExtension_.getLocation()
        );

}

/**
 * @brief Checks whether a given string is a supported HTTP method.
 *
 * @param method (std::string): The HTTP method name to validate.
 *
 * @return (bool): true if the method is supported, false otherwise.
 */
bool cfg::Location::isValidHttpMethod(const std::string& method)
{
    static const char* valid[] = {
        METHOD_GET,
        METHOD_POST,
        METHOD_DELETE,
        METHOD_PUT,
        METHOD_HEAD,
        METHOD_OPTIONS
    };

    for (size_t i = 0; i < sizeof(valid) / sizeof(valid[0]); ++i)
    {
        if (method == valid[i]) return (true);
    }
    return (false);
}
