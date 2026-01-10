#include <stdexcept>

#include "config/parser/Parser.hpp"
#include "config/parser/Tokenizer.hpp"
#include "utils.hpp"

// ===== Constructors & Destructor =====

cfg::Parser::Parser(cfg::Config& config, const Tokenizer& tokenizer)
    : config_(config), tokenizer_(tokenizer), toks_(0), pos_(0)
    {
        parse();
    }


cfg::Parser::~Parser() {}


// ===== Getters =====

const cfg::Config& cfg::Parser::getConfig() const
{
    return (config_);
}

const std::string& cfg::Parser::getFile() const
{
    return (file_);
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
            errorAt(current(), 
                "expected directive name inside 'server' block");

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
            errorAt(current(), 
                "unexpected end of file while parsing directive");

        if (current().getType() == TOKEN_LBRACE)
		{
			if (key == "location")
				break ;
            errorAt(current(), 
                    "unexpected '{' inside directive (missing ';'?)");
		}

        if (current().getType() == TOKEN_RBRACE)
            errorAt(current(), "missing ';' before '}'");

        // ===== Newline / line mismatch check =====
        if (current().getLine() != directiveLine)
            errorAt(current(), "directive values cannot span multiple lines");

        values.push_back(current().getValue());
        ++pos_;
    }
    
	if (key != "location")
    	consume(TOKEN_SEMICOLON, "';' to terminate directive");

    // ===== Dispatch by directive name =====
    if (key == KYWD_LISTEN)
        parseListen(srv, values, token);
    else if (key == KYWD_SERVER_NAME)
        parseServerName(srv, values, token);
    else if (key == KYWD_ROOT)
        parseRoot(srv, values, token);
    else if (key == KYWD_INDEX)
        parseIndexes(srv, values, token);
    else if (key == KYWD_ERROR_PAGE)
        parseErrorPage(srv, values, token);
	else if (key == KYWD_AUTO_INDEX)
        parseAutoIndex(srv, values, token);
    else if (key == KYWD_LOCATION)
        parseLocationBlock(srv, values, token);
	else if (key == KYWD_CMBS)
		parseCMBS(srv, values, token);
    else
    {
        errorAt(current(),
            std::string("unknown directive '") + key +
            "' in 'server' block");
    }
}
