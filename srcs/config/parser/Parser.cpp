#include <stdexcept>

#include "config/parser/Parser.hpp"
#include "config/parser/Tokenizer.hpp"
#include "utils.hpp"

// * ========== Constructors & Destructor ==========

cfg::Parser::Parser(cfg::Config& config, const Tokenizer& tokenizer)
    : config_(config), tokenizer_(tokenizer), toks_(0), pos_(0)
    {
        parse();
    }

cfg::Parser::~Parser() {}


// * =============== Getters ===============

const cfg::Config& cfg::Parser::getConfig() const
{
    return (config_);
}

const std::string& cfg::Parser::getFile() const
{
    return (file_);
}

// * =============== Core parsing logic ===============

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
    SourceLocation srcLoc(current(), file_);
    consume(TOKEN_STRING, "\"server\"");
    consume(TOKEN_LBRACE, "\"{\"");

    cfg::Server srv(srcLoc);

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
            errorAt(current(), 
                "expected directive name inside 'server' block");

        parseServerDirective(srv);
    }

    consume(TOKEN_RBRACE, "\"}\"");
    config_.addServer(srv);
}

// * =============== Directive dispatch ===============

/**
 * @brief Parses a single directive inside a `server { ... }` block.
 *
 * Reads the directive name, collects its arguments, and dispatches to the
 * corresponding parser.
 *
 * Errors:
 * - Throws on unexpected EOF while collecting directive tokens.
 * - Throws if '{' appears in a non-`location` directive (likely missing ';').
 * - Throws if '}' appears before a terminating ';' (missing ';' before '}').
 * - Throws on multiline directive values.
 * - Throws on unknown directives (handled in the dispatch step).
 *
 * @param srv Server instance being configured by the parsed directive.
 *
 * @throws std::runtime_error On syntax errors or unknown directives.
 */
void cfg::Parser::parseServerDirective(cfg::Server& srv)
{
    const Token& token = current();
    const std::string key = token.getValue();
    const int directiveLine = token.getLine(); // store line where directive starts
    ++pos_; // consume directive name

    std::vector<std::string> values;

    while (!is(TOKEN_SEMICOLON))
    {
        if (is(TOKEN_EOF))
            errorAt(current(), 
                "unexpected end of file while parsing directive");

        if (is(TOKEN_LBRACE))
		{
			if (key == KYWD_LOCATION)
				break ;
            errorAt(current(), 
                    "unexpected '{' inside directive (missing ';'?)");
		}

        if (is(TOKEN_RBRACE))
            errorAt(current(), "missing ';' before '}'");

        // Newline / line mismatch check
        if (current().getLine() != directiveLine)
            errorAt(current(), "directive values cannot span multiple lines");
 
        values.push_back(current().getValue());
        ++pos_;
    }

	if (key != KYWD_LOCATION)
    	consume(TOKEN_SEMICOLON, "';' to terminate directive");

    // dispatch by directive name
    dispatchServerDirective(key, srv, values, token);
}

/**
 * @brief Dispatches a parsed `server` directive to its specialized handler.
 *
 * Known directives:
 * - listen, server_name, root, index, error_page, autoindex, location, CMBS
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
    const std::string & key,
    cfg::Server & server,
    const std::vector<std::string> & values,
    const Token & token
)
{
    if (key == KYWD_LISTEN)
        parseListen(server, values, token);
    else if (key == KYWD_SERVER_NAME)
        parseServerName(server, values, token);
    else if (key == KYWD_ROOT)
        parseRoot(server, values, token);
    else if (key == KYWD_INDEX)
        parseIndexes(server, values, token);
    else if (key == KYWD_ERROR_PAGE)
        parseErrorPage(server, values, token);
	else if (key == KYWD_AUTO_INDEX)
        parseAutoIndex(server, values, token);
    else if (key == KYWD_LOCATION)
        parseLocationBlock(server, values, token);
	else if (key == KYWD_CMBS)
		parseCMBS(server, values, token);
    else
    {
        errorAt(current(),
            std::string("unknown directive '") + key +
            "' in 'server' block");
    }
}
