#include "../../includes/cfg/parser/Parser.hpp"
#include "../../includes/cfg/parser/Tokenizer.hpp"
#include "../../includes/cfg/Config.hpp"
#include "../../includes/cfg/Server.hpp"
#include <stdexcept>
#include <cstdlib> // std::atoi
#include "utils.hpp"
// ===== Constructors & Destructor =====

cfg::Parser::Parser(const Tokenizer& tokenizer)
    : tokenizer_(tokenizer), toks_(0), pos_(0)
    {
        parse();
    }

cfg::Parser::~Parser() {}

// ===== Getters =====

const cfg::Config& cfg::Parser::getConfig() const
{
    return (config_);
}

// ===== Core parsing logic =====

/**
    * @brief Main parsing loop.
    *
    * @details
    * - Iterates through tokens from the tokenizer.
    * - Identifies and processes server blocks.
    * - Handles comments and unexpected tokens.
    *
    * @throws std::runtime_error on syntax errors.
**/
void cfg::Parser::parse()
{
    toks_ = &tokenizer_.getTokens();
    pos_ = 0;

    while (current().getType() != TOKEN_EOF)
    {
        if (current().getType() == TOKEN_COMMENT)
        {
            ++pos_;
            continue;
        }

        if (current().getType() == TOKEN_STRING &&
            current().getValue() == KYWD_SERVER)
        {
            parseServerBlock();
            continue;
        }

        errorAt(current(),
            std::string("unexpected token ") + quote(current().getValue()));
    }
}

/**
 * @brief Parse a 'server' block.
 * 
 * @details
 * - Expects the 'server' keyword followed by '{'.
 * - Parses directives within the server block.
 * - Expects the closing '}'.
 * - Adds the parsed server to the configuration.
 * 
 * @throws std::runtime_error on syntax errors.
 **/
void cfg::Parser::parseServerBlock()
{
    consume(TOKEN_STRING, "\"server\"");
    consume(TOKEN_LBRACE, "\"{\"");

    cfg::Server srv;

    while (current().getType() != TOKEN_RBRACE)
    {
        if (current().getType() == TOKEN_EOF)
            errorAt(current(), "unexpected end of file, expecting \"}\"");

        if (current().getType() == TOKEN_COMMENT)
        {
            ++pos_;
            continue;
        }

        if (current().getType() != TOKEN_STRING)
            errorAt(current(), "expected directive name inside 'server' block");

        parseServerDirective(srv);
    }

    consume(TOKEN_RBRACE, "\"}\"");
    config_.addServer(srv);
}

// ===== Directive dispatch =====

/**
 * @brief Parse a server directive.
 * 
 * @details
 * - Identifies the directive by its name.
 * - Collects all arguments until the terminating semicolon.
 * - Dispatches to the appropriate directive parser.
 * 
 * @param srv (cfg::Server&): The server object to configure.
 * 
 * @throws std::runtime_error on syntax errors or unknown directives.
 **/
void cfg::Parser::parseServerDirective(cfg::Server& srv)
{
    const Token& token = current();
    const std::string key = token.getValue();
    const int directiveLine = token.getLine(); // store line where directive starts
    ++pos_; // consume directive name

    std::vector<std::string> values;

    while (current().getType() != TOKEN_SEMICOLON)
    {
        if (current().getType() == TOKEN_EOF)
            errorAt(current(), "unexpected end of file while parsing directive");

        if (current().getType() == TOKEN_LBRACE)
            errorAt(current(), "unexpected '{' inside directive (missing ';'?)");

        if (current().getType() == TOKEN_RBRACE)
            errorAt(current(), "missing ';' before '}'");

        // ===== Newline / line mismatch check =====
        if (current().getLine() != directiveLine)
            errorAt(current(), "directive values cannot span multiple lines");

        values.push_back(current().getValue());
        ++pos_;
    }
    
    consume(TOKEN_SEMICOLON, "';' to terminate directive");

    // ===== Dispatch by directive name =====
    if (key == KYWD_LISTEN)
        parseListen(srv, values, token);
    else if (key == KYWD_SERVER_NAME)
        srv.setServerNames(values);
    else if (key == KYWD_ROOT)
        parseRoot(srv, values);
    else if (key == KYWD_INDEX)
        srv.setIndexes(values);
    else if (key == KYWD_ERROR_PAGE)
        parseErrorPage(srv, values);
    else if (key == "location")
        errorAt(current(), "location directive not yet implemented");
    else
    {
        errorAt(current(),
            std::string("unknown directive '") + key +
            "' in 'server' block");
    }
}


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
    } catch (...) {
        errorAt(token, "invalid port in 'listen' directive");
    }

    if (port <= 0 || port > 65535)
        errorAt(token, "invalid port in 'listen' directive");

    try {
        srv.addListen(ip, static_cast<uint16_t>(port));
    }
    catch(const std::exception& e)
    {
        errorAt(token, e.what());
    }
    
}


void cfg::Parser::parseRoot(cfg::Server& srv, const std::vector<std::string>& values)
{
    if (values.size() != 1)
        errorSimple("invalid number of arguments in 'root' directive");

    srv.setRoot(values[0]);
}

void cfg::Parser::parseErrorPage(cfg::Server& srv, const std::vector<std::string>& values)
{
    if (values.size() != 2)
        errorSimple("invalid number of arguments in 'error_page' directive");

    int code = std::atoi(values[0].c_str());
    if (code < 100 || code > 599)
        errorSimple("invalid status code in 'error_page' directive");

    srv.addErrorPage(static_cast<unsigned short>(code), values[1]);
}
