#include "../../../includes/config/directives/ListenDirective.hpp"
#include "../../../includes/config/parser/Parser.hpp"
#include "../../../includes/config/ConfigValue.hpp"
#include "../../../includes/utils/utils.hpp"

// ===== Individual directive handlers =====

// TODO: check later
/**
 * @brief Parse the 'listen' directive.
 *
 * @details
 * - Syntax: listen [ip:]port [default_server];
 * - Validates IP and port.
 * - Detects default_server flag.
 *
 * @throws std::runtime_error on syntax errors.
 */
void cfg::Parser::parseListen(
    cfg::Server& srv,
    const std::vector<std::string>& values,
    const Token& token)
{
    if (values.empty())
        errorAt(token, "missing argument in 'listen' directive");

    std::string ip = "0.0.0.0";
    std::string portStr;
    bool isDefault = false;

    // Parse arguments
    for (size_t i = 0; i < values.size(); ++i)
    {
        if (values[i] == "default_server")
            isDefault = true;
        else if (portStr.empty())
            portStr = values[i];
        else
            errorAt(token, "invalid argument in 'listen' directive");
    }

    // Split ip:port
    size_t colon = portStr.find(':');
    if (colon != std::string::npos)
    {
        if (portStr.find(':', colon + 1) != std::string::npos)
            errorAt(token, "invalid address format in 'listen' directive");

        ip = portStr.substr(0, colon);
        portStr = portStr.substr(colon + 1);
    }

    int port;
    try 
    {
        port = ft_stoi(portStr);
    }
    catch (const std::exception& e) 
    {
        errorAt(token, "invalid port in 'listen' directive");
    }

    if (port <= 0 || port > 65535)
        errorAt(token, "invalid port in 'listen' directive");

    try 
    {
        srv.addListen(ConfigValue<cfg::ListenDirective>(
            cfg::ListenDirective(
                ip,
                static_cast<uint16_t>(port),
                isDefault),
            token,
            file_
        ));
    }
    catch (const std::exception& e) 
    {
        errorAt(token, e.what());
    }
}

/**
 * @brief Parse the 'server_name' directive.
 *
 * @details
 * - Expects one or more server names as arguments.
 * - Each server name is validated by the Server object.
 * - Stores server names along with source location information.
 *
 * @param srv    (cfg::Server&): The server object to configure.
 * @param values (const std::vector<std::string>&): Directive arguments.
 * @param token  (const Token&): Token used for error reporting.
 *
 * @throws std::runtime_error On syntax errors or invalid server names.
 */
void cfg::Parser::parseServerName(
    cfg::Server& srv,
    const std::vector<std::string>& values,
    const Token& token
)
{
    if (values.empty())
        errorAt(token, "missing argument in 'server_name' directive");

    for (std::vector<std::string>::const_iterator it = values.begin();
        it != values.end();
        ++it
    )
    {
        try
        {
            srv.addServerName(ConfigValue<std::string>(*it, token, getFile()));
        }
        catch (const std::exception& e)
        {
            errorAt(token, e.what());
        }
    }
}

/**
 * @brief Convert size suffix character to multiplier.
 * 
 * @param c (char): The size suffix character ('K', 'M', 'G').
 * 
 * @return (size_t): The corresponding multiplier.
 */
static size_t convertToBit(char c)
{
	if (c == 'K' || c == 'k')
        return (1024);
    else if (c == 'M' || c == 'm')
        return (1024 * 1024);
    else if (c == 'G' || c == 'g')
	{
    	return (1024 * 1024 * 1024);
	}

	return (0);
}

/**
 * @brief Parse the 'client_max_body_size' directive.
 * 
 * @details
 * - Expects a single size argument, optionally suffixed with K, M, or G.
 * - Converts the size to bytes.
 * - Sets the client max body size for the server.
 * 
 * @param srv (cfg::Server&): The server object to configure.
 * @param values (const std::vector<std::string>&): The directive arguments.
 * @param token (const Token&): The token where the directive starts (for error reporting).
 * 
 * @throws std::runtime_error on syntax errors or invalid arguments.
 **/
void cfg::Parser::parseCMBS(
    cfg::Server& srv,
    const std::vector<std::string>& values,
    const Token& token
)
{
    if (values.size() != 1)
        errorAt(token, "invalid number of arguments in 'client_max_body_size' directive");

    const std::string& val = values[0];
    if (val.empty())
        errorAt(token, "missing value in 'client_max_body_size' directive");

    size_t multiplier = 1;
    std::string numberPart = val;
    char lastChar = val[val.size() - 1];

    // === Handle suffixes ===
    if (!std::isdigit(lastChar))
    {
        multiplier = convertToBit(lastChar);
		if (multiplier == 0)
			errorAt(token, "invalid size unit '" + std::string(1, lastChar)
                           + "' in 'client_max_body_size' directive");
        numberPart = val.substr(0, val.size() - 1);
    }

    size_t size;
    try 
    {
        size = static_cast<size_t>(ft_stoi(numberPart)) * multiplier;
    }
    catch (const std::exception&) {
        errorAt(token, "invalid numeric value '" + numberPart
                       + "' in 'client_max_body_size' directive");
    }

    if (size == 0)
        errorAt(token, "client_max_body_size must be greater than 0");

    srv.setClientMaxBodySize(ConfigValue<size_t>(size, token, file_));
}
