#include <stdexcept>

#include "config/parser/Parser.hpp"
#include "config/parser/Tokenizer.hpp"
#include "config/Config.hpp"
#include "utils.hpp"

// =====================================
// ========== Location Parsing ==========
// =====================================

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
    if (values.size() != 1)
        errorAt(
            current(),
		    "invalid number of arguments in 'location' directive"
        );

    const std::string& path = values[0];
    const ConfigValue<std::string>& utilizedPath = 
            ConfigValue<std::string>(path, token, file_);

    consume(TOKEN_LBRACE, "'{' after location path");

    cfg::Location loc(
		utilizedPath, 
		SourceLocation(file_, token.getLine(), token.getColumn())
	);

    while (current().getType() != TOKEN_RBRACE)
    {
        if (current().getType() == TOKEN_EOF)
            errorAt(current(),
			"unexpected end of file, expecting '}'");

        if (current().getType() == TOKEN_COMMENT)
        {
            ++pos_;
            continue;
        }

        if (current().getType() != TOKEN_STRING)
            errorAt(current(),
			"expected directive name inside 'location' block");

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

        // prevent line-breaking between arguments
        if (current().getLine() != directiveLine)
            errorAt(current(), "directive values cannot span multiple lines");

        values.push_back(current().getValue());
        ++pos_;
    }

    consume(TOKEN_SEMICOLON, "';' to terminate directive");

    // ===== Directive Dispatch =====
    if (key == KYWD_ROOT)
        parseRoot(loc, values, token);
    else if (key == KYWD_INDEX)
        parseIndexes(loc, values, token);
    else if (key == KYWD_ERROR_PAGE)
        parseErrorPage(loc, values, token);
    else if (key == KYWD_ACCEPTED_METHODS)
        parseAcceptedMethods(loc, values, token);
    else if (key == KYWD_AUTO_INDEX)
        parseAutoIndex(loc, values, token);
    else if (key == KYWD_UPLOAD_PATH)
        parseUploadPath(loc, values, token);
    else if (key == KYWD_UPLOAD_ENABLE)
        parseUploadEnable(loc, values, token);
    else if (key == KYWD_CGI_PASS)
        parseCgi(loc, values, key, token);
    else if (key == KYWD_CGI_SCRIPT)
        parseCgi(loc, values, key, token);
    else if (key == KYWD_RETURN)
        parseRedirect(loc, values, token);
    else
        errorAt(
            current(), 
            std::string("unknown directive '") + key + "' in 'location' block"
        );
}
