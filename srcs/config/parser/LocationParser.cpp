// ===== Built-in includes =====
#include <stdexcept>

// ===== Custom includes =====
#include "../../../includes/config/parser/Parser.hpp"
#include "../../../includes/config/parser/Tokenizer.hpp"
#include "../../../includes/config/Config.hpp"
#include "../../../includes/utils/utils.hpp"

// * ======================================
// * ========== Location Parsing ==========
// * ======================================

/**
 * @brief Parse a location block and add it to the given server.
 * 
 * @param srv (cfg::Server&): The server to which the location will be added.
 * @param values (std::vector<std::string>): The values following the 'location' keyword.
 * 
 * @throws std::runtime_error on syntax errors or invalid directives.
 */
void cfg::Parser::parseLocationBlock(
    cfg::Server& srv,
	std::vector<std::string> values,
    const Token& token
)
{
    static const size_t EXPECTED_LOCATION_ARGS = 1;

    if (values.size() != EXPECTED_LOCATION_ARGS)
        errorAt(
            current(),
		    "invalid number of arguments in 'location' directive"
        );

    const std::string& path = values[0];
    const SourceLocation srcLoc(SourceLocation(current(), file_));
    const ConfigValue<std::string>& utilizedPath = 
            ConfigValue<std::string>(path, token, file_);

    consume(TOKEN_LBRACE, "'{' after location path");

    cfg::Location loc(utilizedPath, srcLoc);

    while (current().getType() != TOKEN_RBRACE)
    {
        if (isType(TOKEN_EOF)) 
            errorAt(current(), "unexpected end of file, expecting '}'");

        if (isType(TOKEN_COMMENT))
        {
            ++pos_;
            continue ;
        }

        if (!isType(TOKEN_STRING))
            errorAt(
                current(),
			    "expected directive name inside 'location' block"
            );

        parseLocationDirective(loc);
    }

    consume(TOKEN_RBRACE, "'}' to close 'location' block");
    srv.addLocation(loc);
}

/**
 * @brief Parse a directive inside a location block.
 * 
 * @param loc (cfg::Location&): The location object to modify.
 * 
 * @throws std::runtime_error on syntax errors or unknown directives.
 */
void cfg::Parser::parseLocationDirective(cfg::Location& loc)
{
    const Token& token = current();
    const std::string key = token.getValue();
    const size_t directiveLine = token.getLine();
    ++pos_;

    std::vector<std::string> values;

    while (current().getType() != TOKEN_SEMICOLON)
    {
        if (current().getType() == TOKEN_EOF)
            errorAt(current(), "unexpected end of file while parsing directive");

        if (current().getType() == TOKEN_LBRACE)
            errorAt(current(), "unexpected '{' inside directive (missing ';'?)");

        if (current().getType() == TOKEN_RBRACE)
            errorAt(current(), "missing ';' before '}'");

        // prevent line-breaking between arguments
        if (current().getLine() != directiveLine)
            errorAt(current(), "directive values cannot span multiple lines");

        values.push_back(current().getValue());
        ++pos_;
    }

    consume(TOKEN_SEMICOLON, "';' to terminate directive");

    // ===== Directive Dispatch =====
    dispatchLocationDirective(key, loc, values, token);
}

/**
 * @brief Dispatches a directive inside a `location { ... }` block.
 *
 * Routes a parsed directive to its corresponding `location`-level
 * handler based on the directive name.
 *
 * Supported directives:
 * - root
 * - index
 * - error_page
 * - accepted_methods
 * - autoindex
 * - upload_path
 * - upload_enable
 * - cgi_pass
 * - cgi_script
 * - return
 *
 * @param key      Directive name.
 * @param location Target location object being configured.
 * @param values   Directive arguments collected by the parser.
 * @param token    Token corresponding to the directive name (used for error reporting).
 *
 * @throws std::runtime_error
 *         If the directive is unknown or invalid within a `location` block.
 */
void cfg::Parser::dispatchLocationDirective(
    const std::string &key,
    cfg::Location &location,
    const std::vector<std::string> &values,
    const Token &token
)
{
    const LocationDirectiveHandlerMap::const_iterator handler
        = locationHandlerMap_.find(key);

    if (handler == locationHandlerMap_.end())
        errorAt(
            current(),
            std::string("unknown directive '") + key + "' in 'location' block"
        );

    (this->*(handler->second))(location, values, token);
}

void cfg::Parser::parseLocationRoot(
    Location &location,
    const std::vector<std::string> &values,
    const Token &token)
{
    parseRoot(location, values, token);
}

void cfg::Parser::parseLocationIndexes(
    Location &location,
    const std::vector<std::string> &values,
    const Token &token)
{
    parseIndexes(location, values, token);
}

void cfg::Parser::parseLocationErrorPage(
    Location &location,
    const std::vector<std::string> &values,
    const Token &token)
{
    parseErrorPage(location, values, token);
}

void cfg::Parser::parseLocationAutoIndex(
    Location &location,
    const std::vector<std::string> &values,
    const Token &token)
{
    parseAutoIndex(location, values, token);
}

void cfg::Parser::parseLocationCgiPass(
    Location &location,
    const std::vector<std::string> &values,
    const Token &token)
{
    parseCgi(location, values, directive::CGI_PASS, token);
}

void cfg::Parser::parseLocationCgiExt(
    Location &location,
    const std::vector<std::string> &values,
    const Token &token)
{
    parseCgi(location, values, directive::CGI_EXT, token);
}
