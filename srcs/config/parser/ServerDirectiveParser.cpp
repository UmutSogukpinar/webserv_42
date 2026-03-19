// ===== Standard includes =====
#include <limits>

// ===== Custom includes =====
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
    Server& srv,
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

// ===== forward declarations =====
static size_t buildBodySize(
    cfg::Parser* self,
    size_t baseValue,
    size_t multiplier,
    const Token& token
);

static size_t parseBodySizeNumber(
    cfg::Parser* self,
    const std::string& numberPart,
    const Token& token
);

static void extractBodySizeParts(
    cfg::Parser* self,
    const std::string& value,
    const Token& token,
    std::string& numberPart,
    size_t& multiplier
);

static void validateSingleValueDirective(
    cfg::Parser* self,
    const std::vector<std::string>& values,
    const Token& token
);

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
    std::string numberPart;
    size_t multiplier;
    size_t baseValue;
    size_t finalSize;

    validateSingleValueDirective(this, values, token);
    extractBodySizeParts(this, values[0], token, numberPart, multiplier);
    baseValue = parseBodySizeNumber(this, numberPart, token);
    finalSize = buildBodySize(this, baseValue, multiplier, token);

    srv.setClientMaxBodySize(
        ConfigValue<size_t>(finalSize, token, file_)
    );
}

// ============ Utils of parseCMBS() ============

static size_t buildBodySize(
    cfg::Parser* self,
    size_t baseValue,
    size_t multiplier,
    const Token& token
)
{
    const size_t MAX_SIZE = std::numeric_limits<size_t>::max();

    if (baseValue > MAX_SIZE / multiplier)
    {
        self->errorAt(token, "client_max_body_size is too large");
    }

    return (baseValue * multiplier);
}


static size_t parseBodySizeNumber(
    cfg::Parser* self,
    const std::string& numberPart,
    const Token& token
)
{
    static const size_t MIN_CLIENT_BODY_SIZE = 1;

    long parsedValue;

    try
    {
        parsedValue = ft_stoi(numberPart);
    }
    catch (const std::exception&)
    {
        self->errorAt(
            token,
            "invalid numeric value '" + numberPart
            + "' in 'client_max_body_size' directive"
        );
    }

    if (parsedValue < static_cast<long>(MIN_CLIENT_BODY_SIZE))
    {
        self->errorAt(
            token,
            "client_max_body_size must be greater than 0"
        );
    }

    return (static_cast<size_t>(parsedValue));
}

static void extractBodySizeParts(
    cfg::Parser* self,
    const std::string& value,
    const Token& token,
    std::string& numberPart,
    size_t& multiplier
)
{
    static const size_t DEFAULT_BODY_SIZE_MULTIPLIER = 1;
    static const size_t SUFFIX_LENGTH = 1;

    const char lastChar = value[value.size() - 1];

    numberPart = value;
    multiplier = DEFAULT_BODY_SIZE_MULTIPLIER;

    if (std::isdigit(static_cast<unsigned char>(lastChar))) return ;

    multiplier = convertToBit(lastChar);
    if (multiplier == 0)
    {
        self->errorAt(
            token,
            "invalid size unit '" + std::string(1, lastChar)
            + "' in 'client_max_body_size' directive"
        );
    }

    numberPart = value.substr(0, value.size() - SUFFIX_LENGTH);
    if (numberPart.empty())
    {
        self->errorAt(
            token,
            "invalid numeric value '' in 'client_max_body_size' directive"
        );
    }
}

static void validateSingleValueDirective(
    cfg::Parser* self,
    const std::vector<std::string>& values,
    const Token& token
)
{
    if (values.size() != 1)
    {
        self->errorAt(
            token,
            "invalid number of arguments in 'client_max_body_size' directive"
        );
    }

    if (values[0].empty())
    {
        self->errorAt(
            token,
            "missing value in 'client_max_body_size' directive"
        );
    }
}
