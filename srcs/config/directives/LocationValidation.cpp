#include <sys/stat.h>
#include <unistd.h>
#include <set>

#include "../../../includes/config/directives/Location.hpp"
#include "../../../includes/config/exceptions/ConfigLocationError.hpp"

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

    // TODO: check later
    if (!acceptedMethods_.empty()) validateMethods();
	
	validateCgi(srcLoc);
    validateUploadPath();
    validateReturn();
}

/**
 * @brief Validates the semantic correctness of the `return` directive.
 *
 * Validation rules:
 * - If no `return` directive is defined, validation is skipped.
 * - Redirect responses (3xx status codes) must define a return parameter.
 * - When present, the return parameter must not be empty.
 * - For redirects (3xx), the return parameter must be a valid URI,
 *   either an absolute URI or a path starting with '/'.
 * - For non-redirect responses, the return parameter is treated as
 *   response body text and is not further validated.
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
	const bool isRedirect = (code >= 300 && code <= 399);

	if (!hasRedirectUrl_)
	{
		if (isRedirect)
		{
			throw ConfigLocationError(
				"return redirect requires a target",
				returnCode_.getLocation()
			);
		}
		return ;
	}

	const std::string& param = redirectUrl_.getValue();

	if (param.empty())
	{
		throw ConfigLocationError(
			"empty return parameter in 'return' directive",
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
 * @brief Validates the upload path configuration for this location.
 *
 * Validation rules:
 * - If uploads are disabled, validation is skipped.
 * - The `upload_path` must exist and be accessible.
 * - The `upload_path` must point to a directory.
 * - The directory must be writable by the server process.
 *
 * @throws ConfigLocationError
 *         Thrown if the upload path is invalid, inaccessible, or
 *         not writable. The error contains precise configuration
 *         location information for diagnostics.
 */
void cfg::Location::validateUploadPath() const
{
    if (!uploadEnabled_)
        return;

    const std::string& path = uploadPath_.getValue();

    struct stat sb;
    if (stat(path.c_str(), &sb) != 0)
    {
        if (errno == ENOENT)
            throw ConfigLocationError(
                "upload_path does not exist",
                uploadPath_.getLocation()
            );
        if (errno == EACCES)
            throw ConfigLocationError(
                "permission denied for upload_path", 
                uploadPath_.getLocation()
            );

        throw ConfigLocationError(
            "failed to access upload_path",
            uploadPath_.getLocation()
        );
    }

    if (!S_ISDIR(sb.st_mode))
        throw ConfigLocationError(
            "upload_path is not a directory",
            uploadPath_.getLocation()
        );

    if (access(path.c_str(), W_OK) != 0)
        throw ConfigLocationError(
            "upload_path is not writable",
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
 * @brief Validates the logical consistency of CGI directives in a location.
 *
 * Ensures that the CGI-related configuration of this location is
 * logically complete and unambiguous. A location must explicitly
 * either define CGI handling or explicitly disable it.
 *
 * After verifying logical consistency, this function delegates
 * environment- and filesystem-dependent checks to
 * `validateCgiConfiguration()`.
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
 * @brief Validates CGI configuration for this location.
 *
 * Validation rules:
 * - If no `cgi_pass` directive is defined, validation is skipped.
 * - The `cgi_pass` path must exist and be accessible.
 * - The `cgi_pass` path must point to a regular file.
 * - The `cgi_pass` file must have execute permission.
 * - If `cgi_script` is defined, it must be a valid extension starting with '.'.
 *
 * @throws ConfigLocationError
 *         If any CGI validation rule fails. The error contains the exact
 *         configuration location for precise diagnostics.
 */
void cfg::Location::validateCgiConfiguration() const
{
    if (!hasCgiPass_) return ;

    struct stat sb;
    const std::string& path = cgiPass_.getValue();

    if (stat(path.c_str(), &sb) != 0)
    {
        if (errno == ENOENT)
            throw ConfigLocationError(
                "cgi_pass path does not exist",
                cgiPass_.getLocation()
            );
        if (errno == EACCES)
            throw ConfigLocationError(
                "permission denied for cgi_pass path",
                cgiPass_.getLocation()
            );

        throw ConfigLocationError(
            "failed to access cgi_pass path",
            cgiPass_.getLocation()
        );
    }

    if (!S_ISREG(sb.st_mode))
        throw ConfigLocationError(
            "cgi_pass must point to a regular file",
            cgiPass_.getLocation()
        );

    if (access(path.c_str(), X_OK) != 0)
        throw ConfigLocationError(
            "cgi_pass file is not executable",
            cgiPass_.getLocation()
        );

    if (hasCgiScript_)
    {
        const std::string & ext = cgiScript_.getValue();
        if (ext.size() < 2 || ext[0] != '.')
            throw ConfigLocationError(
                "invalid cgi_script extension", 
                cgiScript_.getLocation()
            );
    }
}
