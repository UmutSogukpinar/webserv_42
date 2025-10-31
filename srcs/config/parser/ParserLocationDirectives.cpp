#include <sys/stat.h>
#include <unistd.h>

#include "../../includes/cfg/parser/Parser.hpp"
#include "utils.hpp"

// ================================================
// ========== Location Directive Parsing ==========
// ================================================ 

/**
 * @brief Parse a directive inside a location block.
 * 
 * @param loc (cfg::Location&): The location object to modify.
 * 
 * @throws std::runtime_error on syntax errors or unknown directives.
 */
void cfg::Parser::parseAcceptedMethods(cfg::Location& loc, 
	const std::vector<std::string>& values,
	const Token& token)
{
    if (values.empty())
        errorAt(token, "missing arguments in 'accepted_methods' directive");

    for (std::vector<std::string>::const_iterator it = values.begin();
         it != values.end(); ++it)
    {
        loc.addAcceptedMethod(*it);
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
void cfg::Parser::parseUploadEnable(cfg::Location& loc,
	const std::vector<std::string>& values,
	const Token& token)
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
 * @param loc (cfg::Location&): The location object to modify.
 * @param values (const std::vector<std::string>&): The values of the directive.
 * @param token (const Token&): The token representing the directive for error reporting.
 * 
 * @throws std::runtime_error on syntax errors or invalid paths.
 */
void cfg::Parser::parseUploadPath(cfg::Location& loc,
	const std::vector<std::string>& values,
	const Token& token)
{
    if (values.size() != 1)
        errorAt(token, "invalid number of arguments in 'upload_path' directive");

    const std::string& path = values[0];
    if (path.empty())
        errorAt(token, "missing path in 'upload_path' directive");

    struct stat sb; // TODO: Check later here!!
    if (stat(path.c_str(), &sb) != 0 || !S_ISDIR(sb.st_mode))
        errorAt(token, "invalid or inaccessible upload_path");

    loc.setUploadPath(path);
}

/**
 * @brief Parse CGI-related directives inside a location block.
 * 
 * @param loc (cfg::Location&): The location object to modify.
 * @param values (const std::vector<std::string>&): The values of the directive.
 * @param key (const std::string&): The directive key ('cgi_pass' or 'cgi_script').
 * @param token (const Token&): The token representing the directive for error reporting.
 * 
 * @throws std::runtime_error on syntax errors or invalid values.
 */
void cfg::Parser::parseCgi(cfg::Location& loc,
    const std::vector<std::string>& values,
	const std::string& key,
	const Token& token)
{
    if (values.size() != 1)
        errorAt(token, "invalid number of arguments in '" + key + "' directive");

    const std::string& val = values[0];

    if (val.empty())
        errorAt(token, "missing argument in '" + key + "' directive");

    if (key == KYWD_CGI_PASS)
    {
        if (access(val.c_str(), X_OK) != 0)
            errorAt(token, "invalid or non-executable path in 'cgi_pass' directive");
        loc.setCgiPass(val);
    }
    else // KYWD_CGI_SCRIPT
    {
        if (val[0] != '.')
            errorAt(token, "invalid cgi script extension in 'cgi' directive (must start with '.')");
        loc.setCgiScript(val);
    }
}

/**
 * @brief Parse the 'return' directive inside a location block.
 * 
 * @param loc (cfg::Location&): The location object to modify.
 * @param values (const std::vector<std::string>&): The values of the directive.
 * @param token (const Token&): The token representing the directive for error reporting.
 * 
 * @throws std::runtime_error on syntax errors or invalid values.
 */
void cfg::Parser::parseRedirect(cfg::Location& loc,
    const std::vector<std::string>& values,
	const Token& token)
{
    if (values.empty())
        errorAt(token, "missing arguments in 'return' directive");

    int code = 302;                // default redirect code
    std::string target;            // URL or text body
    bool hasCode = false;

    if (values.size() == 1)
    {
        // Case 1: "return /login;" → implicit 302 redirect
        target = values[0];
    }
    else if (values.size() == 2)
    {
        // Case 2: "return 301 /new;" or "return 200 OK;"
        try
        {
            code = ft_stoi(values[0]);
            hasCode = true;
        }
        catch (const std::exception&)
        {
            errorAt(token, "invalid status code '" + values[0] + "' in 'return' directive");
        }
        target = values[1];
    }
    else
    {
        errorAt(token, "invalid number of arguments in 'return' directive");
    }

    // Validate code range
    if (hasCode && (code < 100 || code > 599))
        errorAt(token, "invalid status code in 'return' directive");

    // --- Case A: redirect (3xx) ---
    if (code >= 300 && code <= 399)
    {
        if (target.empty())
            errorAt(token, "missing redirect target in 'return' directive");

        if (target.find("://") == std::string::npos && target[0] != '/')
            errorAt(token, "invalid redirect URL '" + target + "'");

        loc.setRedirectUrl(target);
        loc.setRedirectCode(code);
        loc.setHasRedirect(true);
    }
    // --- Case B: normal return (no Location header) ---
    else
    {
        loc.setRedirectCode(code);
        loc.setRedirectUrl(target);
        loc.setHasRedirect(false);
    }
}


