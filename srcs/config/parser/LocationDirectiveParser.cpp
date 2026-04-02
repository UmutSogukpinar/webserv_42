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
    static const size_t EXPECTED_UPLOAD_ARGS = 1;
    static const char ON[] = "on";
    static const char OFF[] = "off";

    bool isEnabled = false;

    if (values.size() != EXPECTED_UPLOAD_ARGS)
    {
        errorAt(
            token,
            "invalid number of arguments in 'upload' directive"
        );
    }

    const std::string& val = values[0];

    if (val == ON) isEnabled = true;
    else if (val == OFF) isEnabled = false;
    else
    {
        errorAt(
            token,
            "invalid value '" + val
            + "' in 'upload' directive (expected 'on' or 'off')"
        );
    }

    loc.setUploadEnabled(isEnabled);
}

/**
 * @brief Parse the 'upload_path' directive inside a location block.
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
    static const size_t EXPECTED_UPLOAD_PATH_ARGS = 1;

    if (values.size() != EXPECTED_UPLOAD_PATH_ARGS)
        errorAt(
            token, 
            "invalid number of arguments in 'upload_path' directive"
        );

    const std::string& path = values[0];

    if (path.empty()) errorAt(token, "empty path in 'upload_path' directive");

    loc.setUploadPath(ConfigValue<std::string>(path, token, file_));
}

/**
 * @brief Parses CGI-related directives inside a location block.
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
    const std::string& value = values[0];

    if (key == directive::CGI_PASS)
    {
        validateSingleDirectiveValue(values, key, token);
        parseCgiPass(loc, value, token);
        return ;
    }

    if (key == directive::CGI_SCRIPT)
    {
        validateSingleDirectiveValue(values, key, token);
        parseCgiScript(loc, value, token);
        return ;
    }

    if (key == directive::CGI_EXT)
    {
        parseCgiExtensions(loc, values, token);
        return ;
    }

    errorAt(token, "unknown CGI directive");
}

// =============== Utils of parseCgi() ===============

// forward declaration
static bool isValidCgiExtension(const std::string& extension);

void cfg::Parser::parseCgiExtensions(
    cfg::Location& loc,
    const std::vector<std::string>& values,
    const Token& token
)
{
    std::vector<std::string>::const_iterator value = values.begin();
    for (; value != values.end(); ++value)
    {
        const std::string& extension = *value;

        if (!isValidCgiExtension(extension))
        {
            errorAt(
                token,
                "invalid CGI extension in 'cgi_ext' directive: " + extension
            );
        }

        loc.addCgiExtension(ConfigValue<std::string>(extension, token, file_));
    }
}

/**
 * @brief Parses the "cgi_pass" directive and assigns its value.
 *
 * @param loc   Target location configuration.
 * @param value The CGI pass value (e.g., executable path).
 * @param token Token used for error context.
 */
void cfg::Parser::parseCgiPass(
    cfg::Location& loc,
    const std::string& value,
    const Token& token
)
{
    loc.setHasCgiPass(true);
    loc.setCgiPass(ConfigValue<std::string>(value, token, file_));
}

/**
 * @brief Parses the "cgi_script" directive and assigns its value.
 *
 * @param loc   Target location configuration.
 * @param value The CGI script extension (e.g., ".py", ".php").
 * @param token Token used for error reporting.
 *
 * @throws Calls errorAt() if the extension does not start with '.'.
 */
void cfg::Parser::parseCgiScript(
    cfg::Location& loc,
    const std::string& value,
    const Token& token
)
{
    static const char CGI_EXTENSION_PREFIX = '.';
    const char firstChar = value.at(0);

    if (firstChar != CGI_EXTENSION_PREFIX)
    {
        errorAt(
            token,
            "invalid cgi_script extension (must start with '.')"
        );
    }

    loc.setHasCgiScript(true);
    loc.setCgiScript(ConfigValue<std::string>(value, token, file_));
}

/**
 * @brief Validates that a directive has exactly one non-empty argument.
 *
 * @param values Vector of directive arguments.
 * @param key    Directive name (used for error messages).
 * @param token  Token used for error reporting.
 *
 * @throws Calls errorAt() if:
 * - Argument count is not equal to one.
 * - The argument is empty.
 */
void cfg::Parser::validateSingleDirectiveValue(
    const std::vector<std::string>& values,
    const std::string& key,
    const Token& token
) const
{
    static const size_t EXPECTED_ARG_COUNT = 1;

    if (values.size() != EXPECTED_ARG_COUNT)
        errorAt(token, "invalid number of arguments in '" + key + "' directive");
    
    if (values[0].empty())
        errorAt(token, "empty argument in '" + key + "' directive");
}

/**
 * @brief Checks if a string is a valid CGI extension.
 *
 * @param extension The extension to validate.
 * 
 * @return true if the extension is valid, false otherwise.
 **/
static bool isValidCgiExtension(const std::string& extension)
{
    static const char CGI_EXTENSION_PREFIX = '.';
    static const char PATH_SEPARATOR = '/';

    if (extension.empty()) return (false);
    if (extension[0] != CGI_EXTENSION_PREFIX) return (false);
    if (extension.length() == 1) return (false);

    std::size_t i = 0;
    while (i < extension.length())
    {
        if (extension[i] == PATH_SEPARATOR || std::isspace(extension[i]))
            return (false);

        ++i;
    }

    return (true);
}
