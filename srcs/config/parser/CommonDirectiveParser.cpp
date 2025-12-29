#include "config/parser/Parser.hpp"
#include "utils.hpp"

// ================================
// Individual directive handlers
// ================================

/**
 * @brief Parse the 'index' directive.
 * 
 * @details
 * - Expects one or more index file names as arguments.
 * - Sets the index files for the server.
 * 
 * @param srv (cfg::Server&): The server object to configure.
 * @param values (const std::vector<std::string>&): The directive arguments.
 * @param token (const Token&): The token where the directive starts (for error reporting).
 * 
 * @throws std::runtime_error on syntax errors or invalid arguments.
 **/
void cfg::Parser::parseIndexes(
    cfg::ADirectiveBlocks& directive,
    const std::vector<std::string>& values,
    const Token& token)
{
    if (values.empty())
        errorAt(token, "missing argument in 'index' directive");

    directive.setIndexes(values);
}

/**
 * @brief Parse the 'root' directive.
 * 
 * @details
 * - Expects a single path argument.
 * - Sets the root directory for the server.
 * 
 * @param srv (cfg::Server&): The server object to configure.
 * @param values (const std::vector<std::string>&): The directive arguments.
 * @param token (const Token&): The token where the directive starts (for error reporting).
 * 
 * @throws std::runtime_error on syntax errors or invalid arguments.
 **/
void cfg::Parser::parseRoot(
    cfg::ADirectiveBlocks& directive,
    const std::vector<std::string>& values,
    const Token& token
)
{
    if (values.empty())
        errorAt(token, "missing argument in 'root' directive");
    if (values.size() > 1)
        errorAt(token, "too many arguments in 'root' directive");

    try
    {
        directive.setRoot(ConfigValue(values[0], token, getFile()));
    }
    catch (const std::exception& e)
    {
        errorAt(token, e.what());
    }
}

/**
 * @brief Parse the 'error_page' directive.
 * 
 * @details
 * - Expects one or more status codes followed by a URI/path.
 * - Validates each status code.
 * - Maps each status code to the specified URI/path in the server.
 * 
 * @param srv (cfg::Server&): The server object to configure.
 * @param values (const std::vector<std::string>&): The directive arguments.
 * @param token (const Token&): The token where the directive starts (for error reporting).
 * 
 * @throws std::runtime_error on syntax errors or invalid arguments.
 **/
void cfg::Parser::parseErrorPage(
    cfg::ADirectiveBlocks& directive,
    const std::vector<std::string>& values,
	const Token& token)
{
    if (values.size() < 2)
        errorAt(token, "missing URI in 'error_page' directive");

    // Last argument is always the URI/path
    const std::string& path = values.back();

    // All previous arguments are status codes
    for (size_t i = 0; i < values.size() - 1; ++i)
    {
        int code;
        try
        {
            code = ft_stoi(values[i]);
        }
        catch (std::exception& e) {
            errorAt(token, "invalid status code in 'error_page' directive");
        }

        if (code < 100 || code > 599)
            errorAt(token, "invalid status code in 'error_page' directive");

        try 
        {
            directive.addErrorPage(
                static_cast<uint16_t>(code), 
                ConfigValue(path, token, getFile()));
        }
        catch (const std::exception& e) 
        {
            errorAt(token, e.what());
        }
    }
}

/**
 * @brief Parse the 'auto_index' directive.
 * 
 * @details
 * - Expects a single argument: "on" or "off".
 * - Sets the autoindex flag for the server.
 * 
 * @param srv (cfg::Server&): The server object to configure.
 * @param values (const std::vector<std::string>&): The directive arguments.
 * @param token (const Token&): The token where the directive starts (for error reporting).
 * 
 * @throws std::runtime_error on syntax errors or invalid arguments.
 **/
void cfg::Parser::parseAutoIndex(
    cfg::ADirectiveBlocks& directive,
	const std::vector<std::string>& values,
	const Token& token)
{
    if (values.size() != 1)
        errorAt(token, "invalid number of arguments in 'auto_index' directive");

    const std::string& val = values[0];
    if (val != "on" && val != "off")
        errorAt(token, "invalid value for 'auto_index' directive (expected 'on' or 'off')");

    directive.setAutoIndex(ConfigValue(val == "on", token, getFile()));
}
