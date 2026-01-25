#include <sys/stat.h>
#include <unistd.h>
#include <cerrno>

#include "config/parser/Parser.hpp"
#include "utils.hpp"

// *================================================
// * ========== Location Directive Parsing ==========
// * ================================================ 

/**
 * @brief Parse the 'accepted_methods' directive inside a location block.
 *
 * @details
 * - Expects one or more HTTP method names.
 * - Each method is validated and added to the location configuration.
 *
 * @param loc (cfg::Location&): The location object to configure.
 * @param values (const std::vector<std::string>&): The directive arguments.
 * @param token (const Token&): The token where the directive starts
 *        (used for error reporting).
 *
 * @throws std::runtime_error if the directive has no arguments
 *         or contains invalid HTTP methods.
 */
void cfg::Parser::parseAcceptedMethods(
    cfg::Location& loc,
    const std::vector<std::string>& values,
    const Token& token
)
{
    if (values.empty())
        errorAt(token, "missing arguments in 'accepted_methods' directive");

    for (
        std::vector<std::string>::const_iterator it = values.begin();
        it != values.end();
        ++it
    )
    {
        try
        {
            loc.addAcceptedMethod(
                ConfigValue<std::string>(*it, token, file_)
            );
        }
        catch (const std::exception& e)
        {
            errorAt(token, e.what());
        }
    }
}


/**
 * @brief Parse the 'upload' directive inside a location block.
 * 
 * @param loc (cfg::Location&): The location object to modify.
 * @param values (const std::vector<std::string>&): The values of the directive.
 * @param token (const Token&): The token representing the directive for error reporting.
 * 
 * @throws std::runtime_error on syntax errors or invalid values.
 */
void cfg::Parser::parseUploadEnable(
    cfg::Location& loc,
	const std::vector<std::string>& values,
	const Token& token
)
{
    if (values.size() != 1)
        errorAt(token, "invalid number of arguments in 'upload' directive");

    const std::string& val = values[0];
    if (val == "on")
        loc.setUploadEnabled(true);
    else if (val == "off")
        loc.setUploadEnabled(false);
    else
        errorAt(token,
			"invalid value '" + val +
			"' in 'upload' directive (expected 'on' or 'off')");
}

/**
 * @brief Parse the 'upload_path' directive inside a location block.
 *
 * @details
 * - Expects exactly one argument.
 * - The path must exist.
 * - The path must be a directory.
 * - The path must be accessible by the process.
 *
 * @param loc   (cfg::Location&): Location object to configure.
 * @param values(const std::vector<std::string>&): Directive arguments.
 * @param token (const Token&): Token for precise error reporting.
 *
 * @throws std::runtime_error If the directive syntax is invalid
 *         or the path is not a valid directory.
 */
void cfg::Parser::parseUploadPath(
    cfg::Location& loc,
    const std::vector<std::string>& values,
    const Token& token
)
{
    if (values.size() != 1)
        errorAt(token, "invalid number of arguments in 'upload_path' directive");

    const std::string& path = values[0];
    if (path.empty())
        errorAt(token, "empty path in 'upload_path' directive");

    struct stat sb;
    if (stat(path.c_str(), &sb) != 0)
    {
        if (errno == ENOENT)
            errorAt(token, "upload_path does not exist");
        else if (errno == EACCES)
            errorAt(token, "permission denied for upload_path");
        else
            errorAt(token, "failed to access upload_path");
    }

    if (!S_ISDIR(sb.st_mode))
        errorAt(token, "upload_path is not a directory");

    loc.setUploadPath(ConfigValue<std::string>(path, token, file_));
}


/**
 * @brief Parse CGI-related directives inside a location block.
 *
 * @details
 * Supports:
 * - cgi_pass   : Path to the CGI executable (must exist and be executable)
 * - cgi_script : CGI script file extension (must start with '.')
 *
 * Each directive expects exactly one argument.
 *
 * @param loc    (cfg::Location&): Location object to configure.
 * @param values (const std::vector<std::string>&): Directive arguments.
 * @param key    (const std::string&): Directive keyword.
 * @param token  (const Token&): Token for precise error reporting.
 *
 * @throws std::runtime_error On syntax errors or invalid directive values.
 */
void cfg::Parser::parseCgi(
    cfg::Location& loc,
    const std::vector<std::string>& values,
    const std::string& key,
    const Token& token
)
{
    if (values.size() != 1)
        errorAt(token, "invalid number of arguments in '" + key + "' directive");

    const std::string& value = values[0];
    if (value.empty())
        errorAt(token, "empty argument in '" + key + "' directive");

    struct stat sb;

    if (key == KYWD_CGI_PASS)
    {
        if (stat(value.c_str(), &sb) != 0)
        {
            if (errno == ENOENT)
                errorAt(token, "cgi_pass path does not exist");
            else if (errno == EACCES)
                errorAt(token, "permission denied for cgi_pass path");
            else
                errorAt(token, "failed to access cgi_pass path");
        }

        if (!S_ISREG(sb.st_mode))
            errorAt(token, "cgi_pass must point to a regular file");

        if (access(value.c_str(), X_OK) != 0)
            errorAt(token, "cgi_pass file is not executable");

        loc.setCgiPass(ConfigValue<std::string>(value, token, file_));
    }
    else if (key == KYWD_CGI_SCRIPT)
    {
        if (value[0] != '.')
            errorAt(token,
                "invalid cgi_script extension (must start with '.')");

        loc.setCgiScript(ConfigValue<std::string>(value, token, getFile()));
    }
    else
        errorAt(token, "unknown CGI directive");
}

// TODO: Consider about that function
/**
 * @brief Parse the 'return' directive inside a location block.
 *
 * @details
 * Supported forms:
 * - return <uri>;
 *      → Implicit 302 redirect
 *
 * - return <status> <uri_or_text>;
 *      → Explicit status code and target
 *
 * For 3xx status codes, the target is treated as a redirect URI.
 * For non-3xx codes, the target is treated as a response body.
 *
 * @param loc    (cfg::Location&): The location object to modify.
 * @param values (const std::vector<std::string>&): Directive arguments.
 * @param token  (const Token&): Token used for error reporting.
 *
 * @throws std::runtime_error On syntax errors or invalid values.
 */
void cfg::Parser::parseRedirect(
    cfg::Location& loc,
    const std::vector<std::string>& values,
    const Token& token
)
{
    if (values.empty())
        errorAt(token, "missing arguments in 'return' directive");

    int         code   = 302;   // Default redirect code
    std::string target;
    bool        hasCode = false;
    loc.setHasReturn(true);

    if (values.size() == 1)
    {
        target = values[0];
    }
    else if (values.size() == 2)
    {
        try
        {
            code = ft_stoi(values[0]);
            hasCode = true;
        }
        catch (const std::exception&)
        {
            errorAt(
                token,
                "invalid status code '" + values[0] + "' in 'return' directive"
            );
        }

        target = values[1];
    }
    else
        errorAt(token, "invalid number of arguments in 'return' directive");
    
    if (hasCode && (code < 100 || code > 599))
        errorAt(token, "invalid status code in 'return' directive");

    if (target.empty())
        errorAt(token, "empty return target in 'return' directive");

    // === Redirect (3xx) ===
    if (code >= 300 && code <= 399)
    {
        if (target[0] != '/' && target.find("://") == std::string::npos)
        {
            errorAt(
                token,
                "invalid redirect URI '" + target +
                "' (must be absolute or start with '/')"
            );
        }

        loc.setRedirectCode(ConfigValue<int>(code, token, file_));
        loc.setRedirectUrl(ConfigValue<std::string>(target, token, file_));
    }
    // === Non-redirect response ===
    else
    {
        loc.setRedirectCode(ConfigValue<int>(code, token, file_));
    }
}



