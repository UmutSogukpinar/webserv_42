// ===== Custom includes =====
#include "../../../includes/config/parser/Parser.hpp"
#include "../../../includes/utils/utils.hpp"

// * ================================================================
// * Individual directive handlers
// * ================================================================

/**
 * @brief Parse the 'index' directive.
 * 
 * @details
 * - Expects one or more index file names as arguments.
 * - Sets the index files for the server.
 * 
 * @param srv (cfg::Server &): The server object to configure.
 * @param values (const std::vector<std::string> &): The directive arguments.
 * @param token (const Token &): The token where the directive starts 
 *                               (for error reporting).
 * 
 * @throws std::runtime_error on syntax errors or invalid arguments.
 **/
void cfg::Parser::parseIndexes(
    cfg::ACommonDirectives& directive,
    const std::vector<std::string>& values,
    const Token& token)
{
    if (values.empty())
        errorAt(token, "missing argument in 'index' directive");

    directive.addIndexes(makeConfigValues(values, token));
}

/**
 * @brief Parse the 'root' directive.
 *
 * @details
 * - Expects exactly one path argument.
 * - Sets the root directory for the current directive block.
 *
 * @param directive (cfg::ACommonDirectives&): The directive block to configure.
 * @param values (const std::vector<std::string>&): The directive arguments.
 * @param token (const Token&): The token where the directive starts
 *        (used for error reporting).
 *
 * @throws std::runtime_error if the directive has missing or extra arguments.
 */
void cfg::Parser::parseRoot(
    cfg::ACommonDirectives& directive,
    const std::vector<std::string>& values,
    const Token& token
)
{
	directive.setRootSet(true);

    if (values.empty())
        errorAt(token, "missing argument in 'root' directive");

    if (values.size() > 1)
        errorAt(token, "too many arguments in 'root' directive");

    directive.setRoot(ConfigValue<std::string>(values[0], token, file_));
}

/**
 * @brief Parse the 'error_page' directive.
 *
 * @details
 * - Expects one or more HTTP status codes followed by a URI/path.
 * - Validates each status code.
 * - Maps each status code to the specified URI/path.
 *
 * @param directive (cfg::ACommonDirectives&): The directive block to configure.
 * @param values (const std::vector<std::string>&): The directive arguments.
 * @param token (const Token&): The token where the directive starts
 *        (used for error reporting).
 *
 * @throws std::runtime_error if the directive has invalid or missing arguments.
 */
void cfg::Parser::parseErrorPage(
    cfg::ACommonDirectives& directive,
    const std::vector<std::string>& values,
    const Token& token)
{
    if (values.size() < 2)
    {
        errorAt(token, "missing URI in 'error_page' directive");
    }
	
	std::vector<std::string>::const_iterator errorCode = values.begin();
    std::vector<std::string>::const_iterator it_last = values.end() - 1;
    ConfigValue<std::string> pathValue(*it_last, token, file_);

    for (; errorCode != it_last; ++errorCode)
    {
        int code;

        try 
        {
            code = ft_stoi(*errorCode);
        }
        catch (const std::exception&)
        {
            errorAt(token, "invalid status code in 'error_page' directive");
        }

        if (code < 100 || code > 599)
            errorAt(token, "invalid status code in 'error_page' directive");

        directive.addErrorPage(static_cast<uint16_t>(code), pathValue);
    }
}

/**
 * @brief Parse the 'auto_index' directive.
 *
 * @details
 * - Expects exactly one argument: "on" or "off".
 * - Sets the autoindex flag for the current directive block.
 *
 * @param directive (cfg::ACommonDirectives&): The directive block to configure.
 * @param values (const std::vector<std::string>&): The directive arguments.
 * @param token (const Token&): The token where the directive starts
 *        						(used for error reporting).
 *
 * @throws std::runtime_error if the directive has invalid arguments.
 */
void cfg::Parser::parseAutoIndex(
    cfg::ACommonDirectives& directive,
    const std::vector<std::string>& values,
    const Token& token)
{
	directive.setAutoIndexSet(true);
    const std::string ON = "on";
    const std::string OFF = "off";

    if (values.size() != 1)
        errorAt(token, "invalid number of arguments in 'auto_index' directive");

    const std::string& val = values[0];

    if (val != ON && val != OFF)
        errorAt(
            token,
            "invalid value for 'auto_index' directive (expected 'on' or 'off')"
        );

    directive.setAutoIndex(
        ConfigValue<bool>(val == ON, token, file_)
    );
}
