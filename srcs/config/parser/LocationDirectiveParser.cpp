// ===== Standard includes =====
#include <cerrno>

// ===== Custom includes =====
#include "../../../includes/config/parser/Parser.hpp"
#include "../../../includes/utils/utils.hpp"

// * ================================================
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
    const std::string ON = "on";
    const std::string OFF = "off";

    if (values.size() != 1)
        errorAt(
            token, 
            "invalid number of arguments in 'upload' directive"
        );

    const std::string& val = values[0];
    if (val == ON) loc.setUploadEnabled(true);
    else if (val == OFF) loc.setUploadEnabled(false);
    else
        errorAt(token,
			"invalid value '" + val +
			"' in 'upload' directive (expected 'on' or 'off')"
        );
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

    loc.setUploadPath(ConfigValue<std::string>(path, token, file_));
}

/**
 * @brief Parses CGI-related directives inside a location block.
 *
 * Supported directives:
 * - cgi_pass   : Path to the CGI executable (stored as-is)
 * - cgi_script : CGI script file extension (must start with '.')
 *
 * Each directive expects exactly one argument.
 *
 * @param loc    Location object to populate.
 * @param values Directive arguments.
 * @param key    Directive keyword.
 * @param token  Token used for precise error reporting.
 *
 * @throws std::runtime_error
 *         Thrown on syntax errors, unknown directives, or invalid
 *         directive formats.
 */
void cfg::Parser::parseCgi(
    cfg::Location& loc,
    const std::vector<std::string>& values,
    const std::string& key,
    const Token& token
)
{
    const static char DOT = '.';

    if (values.size() != 1)
        errorAt(token, "invalid number of arguments in '" + key + "' directive");

    loc.setUploadEnabled(true);
    const std::string& value = values[0];

    if (value.empty()) errorAt(token, "empty argument in '" + key + "' directive");

    if (key == directive::CGI_PASS)
    {
        loc.setHasCgiPass(true);
        loc.setCgiPass(ConfigValue<std::string>(value, token, file_));
    }
    else if (key == directive::CGI_SCRIPT)
    {
        loc.setHasCgiScript(true);

        if (value[0] != DOT)
            errorAt(token,
                "invalid cgi_script extension (must start with '.')");

        loc.setCgiScript(ConfigValue<std::string>(value, token, getFile()));
    }
    else
        errorAt(token, "unknown CGI directive");
}
