#include "../../../includes/config/directives/ListenDirective.hpp"
#include "../../../includes/config/parser/Parser.hpp"
#include "../../../includes/config/ConfigValue.hpp"
#include "../../../includes/utils/utils.hpp"

// * ================================================
// * =========== Listen Directive Parsing ===========
// * ================================================ 

/**
 * @brief Parse the 'listen' directive.
 *
 * @details
 * Syntax:
 * - listen port;
 * - listen ip:port;
 * - listen port default_server;
 * - listen ip:port default_server;
 *
 * @throws std::runtime_error on invalid syntax or duplicate listen rules.
 */
void cfg::Parser::parseListen(
    cfg::Server& srv,
    const std::vector<std::string>& values,
    const Token& token)
{
    std::string ip;
    std::string portStr;
    bool isDefault;
    uint16_t port;

    extractListenArgs(values, token, portStr, isDefault);
    splitListenAddress(portStr, token, ip, portStr);
    port = parseListenPort(portStr, token);
    addListenDirective(srv, token, ip, port, isDefault);
}

/**
 * @brief Extract the raw address and default_server flag.
 *
 * @param values Directive arguments.
 * @param token Current token for error reporting.
 * @param address Output raw address string.
 * @param isDefault Output default_server flag.
 *
 * @throws std::runtime_error if arguments are invalid.
 */
void cfg::Parser::extractListenArgs(
    const std::vector<std::string>& values,
    const Token& token,
    std::string& address,
    bool& isDefault)
{
    const char* const DEFAULT_SERVER = "default_server";
    isDefault = false;
    address = "";

    if (values.empty())
        errorAt(token, "missing argument in 'listen' directive");

    std::vector<std::string>::const_iterator value = values.begin();
    for (; value != values.end(); ++value)
    {
        if (*value == DEFAULT_SERVER) isDefault = true;
        else if (address.empty()) address = *value;
        else
            errorAt(token, "invalid argument in 'listen' directive");
        
    }
}

/**
 * @brief Split a raw listen address into IP and port string.
 *
 * @param address Raw address value.
 * @param token Current token for error reporting.
 * @param ip Output IP address.
 * @param portStr Output port string.
 *
 * @throws std::runtime_error if address format is invalid.
 */
void cfg::Parser::splitListenAddress(
    const std::string& address,
    const Token& token,
    std::string& ip,
    std::string& portStr
)
{
    const char LISTEN_SEPARATOR = ':';
    const char* const DEFAULT_IP = "0.0.0.0";

    size_t colon;

    ip = DEFAULT_IP;
    portStr = address;

    colon = address.find(LISTEN_SEPARATOR);
    if (colon == std::string::npos) return ;

    if (address.find(LISTEN_SEPARATOR, colon + 1) != std::string::npos)
        errorAt(token, "invalid address format in 'listen' directive");

    ip = address.substr(0, colon);
    portStr = address.substr(colon + 1);

    if (ip.empty() || portStr.empty())
        errorAt(token, "invalid address format in 'listen' directive");
}

/**
 * @brief Parse and validate the listen port.
 *
 * @param portStr Raw port string.
 * @param token Current token for error reporting.
 *
 * @return Parsed port as uint16_t.
 *
 * @throws std::runtime_error if port is invalid.
 */
uint16_t cfg::Parser::parseListenPort(
    const std::string& portStr,
    const Token& token
)
{
    int port = 0;
    static const int MAX_PORT = 65535;
    static const int MIN_PORT = 1;

    try
    {
        port = ft_stoi(portStr);
    }
    catch (const std::exception&)
    {
        errorAt(token, "invalid port in 'listen' directive");
    }

    if (port < MIN_PORT || port > MAX_PORT)
        errorAt(token, "invalid port in 'listen' directive");

    return (static_cast<uint16_t>(port));
}

/**
 * @brief Build and add a listen directive to the server.
 *
 * @param srv Target server.
 * @param token Current token for error reporting.
 * @param ip Parsed IP address.
 * @param port Parsed port.
 * @param isDefault Whether the directive is default_server.
 *
 * @throws std::runtime_error if insertion fails.
 */
void cfg::Parser::addListenDirective(
    Server& srv,
    const Token& token,
    const std::string& ip,
    uint16_t port,
    bool isDefault)
{
    try
    {
        srv.addListen(
            ConfigValue<cfg::ListenDirective>(
                cfg::ListenDirective(ip, port, isDefault),
                token,
                file_
            )
        );
    }
    catch (const std::exception& e)
    {
        errorAt(token, e.what());
    }
}
