// ===== Standard includes =====
#include <stdexcept>

// ===== Custom includes =====
#include "../../../includes/config/parser/Parser.hpp"
#include "../../../includes/config/parser/Tokenizer.hpp"
#include "../../../includes/utils/utils.hpp"

// ========== Constructors & Destructor ==========

cfg::Parser::Parser(cfg::Config &config, const Tokenizer &tokenizer)
    : config_(config),
    tokenizer_(tokenizer),
    toks_(0), pos_(0)
{
    parse();
}

cfg::Parser::~Parser() {}

// =============== Core parsing logic ===============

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

    while (!isType(TOKEN_EOF))
    {
        skipTrivials();

        if (isType(TOKEN_STRING) && isValue(directive::SERVER))
        {
            parseServerBlock();
            continue ;
        }

        errorAt(
            current(),
            std::string("unexpected token ") + quote(current().getValue())
        );
    }
}

/**
 * @brief Parse a 'server' block.
 *
 * @throws std::runtime_error on syntax errors.
 **/
void cfg::Parser::parseServerBlock()
{
    SourceLocation srcLoc(current(), file_);
    consume(TOKEN_STRING, directive::SERVER);
    consume(TOKEN_LBRACE, symbol::LBRACE);

    cfg::Server srv(srcLoc);

    while (!isType(TOKEN_RBRACE))
    {
        if (isType(TOKEN_EOF))
            errorAt(
                current(),
                "unexpected end of file, expecting \"}\""
            );

        skipTrivials();

        if (!isType(TOKEN_STRING))
            errorAt(
                current(), 
                "expected directive name inside 'server' block"
            );

        parseServerDirective(srv);
    }

    consume(TOKEN_RBRACE, symbol::RBRACE);
    config_.addServer(srv);
}

// =============== Directive dispatch ===============

/**
 * @brief Parses a single directive inside a `server { ... }` block.
 *
 * Reads the directive name, collects its arguments, and dispatches to the
 * corresponding parser.
 *
 * @param srv Server instance being configured by the parsed directive.
 *
 * @throws std::runtime_error On syntax errors or unknown directives.
 */
void cfg::Parser::parseServerDirective(cfg::Server &srv)
{
    const Token &token = current();
    const std::string key = token.getValue();
    const size_t directiveLineStart = token.getLine();
    ++pos_; // consume directive name

    std::vector<std::string> values;

    while (!isType(TOKEN_SEMICOLON))
    {
        if (isType(TOKEN_EOF))
            errorAt(
                current(),
                "unexpected end of file while parsing directive"
            );

        if (isType(TOKEN_LBRACE))
        {
            if (key == directive::LOCATION) break;
            errorAt(
                current(),
                "unexpected '{' inside directive (missing ';'?)"
            );
        }

        if (isType(TOKEN_RBRACE)) errorAt(current(), "missing ';' before '}'");

        // Newline / line mismatch check
        if (!isLine(directiveLineStart))
            errorAt(current(), "directive values cannot span multiple lines");

        values.push_back(current().getValue());
        ++pos_;
    }

    if (key != directive::LOCATION)
        consume(TOKEN_SEMICOLON, "';' to terminate directive");

    dispatchServerDirective(key, srv, values, token);
}

/**
 * @brief Dispatches a parsed `server` directive to its specialized handler.
 *
 * Known directives:
 * - listen, server_name, root, index,
 *  error_page, autoindex, location, client_max_body_size
 *
 * @param key    Directive name token value (e.g., "listen").
 * @param server Target server object to mutate.
 * @param values Directive arguments collected by parseServerDirective().
 * @param token  Token of the directive name (used for error reporting).
 *
 * @throws std::runtime_error If the directive name is unknown or a handler
 *         reports a syntax/semantic error.
 */
void cfg::Parser::dispatchServerDirective(
    const std::string &key,
    cfg::Server &server,
    const std::vector<std::string> &values,
    const Token &token)
{
    if (key == directive::LISTEN)
        parseListen(server, values, token);
    else if (key == directive::SERVER_NAME)
        parseServerName(server, values, token);
    else if (key == directive::ROOT)
        parseRoot(server, values, token);
    else if (key == directive::INDEX)
        parseIndexes(server, values, token);
    else if (key == directive::ERROR_PAGE)
        parseErrorPage(server, values, token);
    else if (key == directive::AUTOINDEX)
        parseAutoIndex(server, values, token);
    else if (key == directive::LOCATION)
        parseLocationBlock(server, values, token);
    else if (key == directive::CLIENT_MAX_BODY_SIZE)
        parseCMBS(server, values, token);
    else
    {
        errorAt(
            current(),
            std::string("unknown directive '") + key +
                "' in 'server' block"
        );
    }
}

// =============== Getters ===============

const cfg::Config &cfg::Parser::getConfig() const
{
    return (config_);
}

const std::string &cfg::Parser::getFile() const
{
    return (file_);
}
