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
    static const int MAX_VALUE_SIZE = 1;
	directive.setRootSet(true);

    if (values.empty())
        errorAt(token, "missing argument in 'root' directive");

    if (values.size() > MAX_VALUE_SIZE)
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
    const Token& token
)
{
    static const size_t MIN_ERROR_PAGE_ARGS = 2;
    static const int HTTP_STATUS_MIN = 100;
    static const int HTTP_STATUS_MAX = 599;

    if (values.size() < MIN_ERROR_PAGE_ARGS)
        errorAt(token, "missing URI in 'error_page' directive");
    

    std::vector<std::string>::const_iterator codeIt = values.begin();
    std::vector<std::string>::const_iterator uriIt  = values.end();
    --uriIt; // last element = URI

    ConfigValue<std::string> pathValue(*uriIt, token, file_);

    for (; codeIt != uriIt; ++codeIt)
    {
        int code = 0;

        try
        {
            code = ft_stoi(*codeIt);
        }
        catch (const std::exception&)
        {
            errorAt(token, "invalid status code in 'error_page' directive");
        }

        if (code < HTTP_STATUS_MIN || code > HTTP_STATUS_MAX)
            errorAt(token, "invalid status code in 'error_page' directive");
        

        directive.addErrorPage(static_cast<uint16_t>(code), pathValue);
    }
}

/**
 * @brief Parse the 'auto_index' directive.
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
    size_t EXPECTED_AUTO_INDEX_ARGS = 1;
    directive.setAutoIndexSet(true);

    if (values.size() != EXPECTED_AUTO_INDEX_ARGS)
    {
        errorAt(token, "invalid number of arguments in 'auto_index' directive");
    }

    const bool isEnabled = parseOnOff(values[0], token);
    directive.setAutoIndex(ConfigValue<bool>(isEnabled, token, file_));
}

/**
 * @brief Parses an "on"/"off" string value into a boolean.
 *
 * @param val   The string value to parse.
 * @param token Token used for error reporting.
 *
 * @return true  If val is "on".
 * @return false If val is "off".
 *
 * @throws Calls errorAt() if val is neither "on" nor "off".
 */
bool cfg::Parser::parseOnOff(const std::string& val, const Token& token)
{
    const std::string ON = "on";
    const std::string OFF = "off";

    if (val == ON) return (true);
    if (val == OFF) return (false);

    errorAt(
        token,
        "invalid value for 'auto_index' directive (expected 'on' or 'off')"
    );

    return (false);
}
