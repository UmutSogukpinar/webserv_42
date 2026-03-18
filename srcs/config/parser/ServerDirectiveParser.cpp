#include "../../../includes/config/parser/Parser.hpp"
#include "../../../includes/config/ConfigValue.hpp"
#include "../../../includes/utils/utils.hpp"

// ===== Individual directive handlers =====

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

    std::vector<std::string>::const_iterator value = values.begin();
    for (; value != values.end(); ++value)
    {
        try
        {
            srv.addServerName(ConfigValue<std::string>(*value, token, getFile()));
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
    switch (c)
    {
        case 'K':
        case 'k':
            return (SizeUnit::KB);
        case 'M':
        case 'm':
            return (SizeUnit::MB);
        case 'G':
        case 'g':
            return (SizeUnit::GB);
        default:
            return (0);
    }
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

    size_t size = 0;
    try 
    {
        size = static_cast<size_t>(ft_stoi(numberPart)) * multiplier;
    }
    catch (const std::exception&) 
    {
        errorAt(
            token,
            "invalid numeric value '" + 
            numberPart+ "' in 'client_max_body_size' directive"
        );
    }

    if (size == 0)
        errorAt(token, "client_max_body_size must be greater than 0");

    srv.setClientMaxBodySize(ConfigValue<size_t>(size, token, file_));
}
