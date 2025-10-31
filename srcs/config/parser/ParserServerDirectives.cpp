#include "cfg/parser/Parser.hpp"
#include "utils.hpp"

// ===== Individual directive handlers =====

/**
 * @brief Parse the 'listen' directive.
 * 
 * @details
 * - Expects one argument in the form [ip:]port.
 * - Validates the port number.
 * - Adds the listen address to the server.
 * 
 * @param srv (cfg::Server&): The server object to configure.
 * @param values (const std::vector<std::string>&): The directive arguments.
 * @param token (const Token&): The token where the directive starts (for error reporting).
 * 
 * @throws std::runtime_error on syntax errors or invalid arguments.
 **/
void cfg::Parser::parseListen(cfg::Server& srv,
    const std::vector<std::string>& values, const Token& token)
{
    if (values.empty())
        errorAt(token, "missing argument in 'listen' directive");
    if (values.size() > 1)
        errorAt(token, "too many arguments in 'listen' directive");

    std::string ip = "0.0.0.0";
    std::string portStr = values[0];
    size_t colon = values[0].find(':');

    if (colon != std::string::npos)
    {
        if (values[0].find(':', colon + 1) != std::string::npos)
            errorAt(token, "invalid format in 'listen' directive");
        ip = values[0].substr(0, colon);
        portStr = values[0].substr(colon + 1);
    }

    int port;
    try {
        port = ft_stoi(portStr);
    }
    catch (std::exception& e) {
        errorAt(token, "invalid port in 'listen' directive");
    }

    if (port <= 0 || port > 65535)
        errorAt(token, "invalid port in 'listen' directive");

    try {
        srv.addListen(ip, static_cast<uint16_t>(port));
    }
    catch(const std::exception& e) {
        errorAt(token, e.what());
    }
}

/**
 * @brief Parse the 'server_name' directive.
 * 
 * @details
 * - Expects one or more server names as arguments.
 * - Validates each server name.
 * - Sets the server names for the server.
 * 
 * @param srv (cfg::Server&): The server object to configure.
 * @param values (const std::vector<std::string>&): The directive arguments.
 * @param token (const Token&): The token where the directive starts (for error reporting).
 * 
 * @throws std::runtime_error on syntax errors or invalid arguments.
 **/
void cfg::Parser::parseServerName(cfg::Server& srv,
    const std::vector<std::string>& values,
    const Token& token)
{
    if (values.empty())
        errorAt(token, "missing argument in 'server_name' directive");

    try {
        srv.setServerNames(values);
    }
    catch(const std::exception& e) {
        errorAt(current(), e.what());
    }
}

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
void cfg::Parser::parseIndexes(cfg::ADirectiveBlocks& directive,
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
void cfg::Parser::parseRoot(cfg::ADirectiveBlocks& directive,
    const std::vector<std::string>& values,
    const Token& token)
{
    if (values.empty())
        errorAt(token, "missing argument in 'root' directive");
    if (values.size() > 1)
        errorAt(token, "too many arguments in 'root' directive");

    try{
        directive.setRoot(values[0]);
    }
    catch (const std::exception& e){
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
void cfg::Parser::parseErrorPage(cfg::ADirectiveBlocks& directive,
    const std::vector<std::string>& values, const Token& token)
{
    if (values.size() < 2)
        errorAt(token, "missing URI in 'error_page' directive");

    // Last argument is always the URI/path
    const std::string& path = values.back();

    // All previous arguments are status codes
    for (size_t i = 0; i < values.size() - 1; ++i)
    {
        int code;
        try {
            code = ft_stoi(values[i]);
        }
        catch (std::exception& e) {
            errorAt(token, "invalid status code in 'error_page' directive");
        }

        if (code < 100 || code > 599)
            errorAt(token, "invalid status code in 'error_page' directive");

        try {
            directive.addErrorPage(static_cast<uint16_t>(code), path);
        }
        catch (const std::exception& e) {
            errorAt(token, e.what());
        }
    }
}

