#include "../../includes/cfg/parser/Parser.hpp"
#include "../../includes/cfg/parser/Tokenizer.hpp"
#include "../../includes/cfg/Config.hpp"
#include "../../includes/cfg/Server.hpp"
#include "../../includes/cfg/Location.hpp"
#include <stdexcept>
#include <cstdlib> // std::atoi
#include "utils.hpp"

// =====================================
// ========== Location Parsing ==========
// =====================================

void cfg::Parser::parseLocationBlock(cfg::Server& srv)
{
    consume(TOKEN_STRING, "\"location\"");

    if (current().getType() != TOKEN_STRING)
        errorAt(current(), "expected path after 'location'");

    std::string path = current().getValue();
    ++pos_; // consume path
    consume(TOKEN_LBRACE, "'{' after location path");

    cfg::Location loc(path);

    while (current().getType() != TOKEN_RBRACE)
    {
        if (current().getType() == TOKEN_EOF)
            errorAt(current(), "unexpected end of file, expecting '}'");

        if (current().getType() == TOKEN_COMMENT)
        {
            ++pos_;
            continue;
        }

        if (current().getType() != TOKEN_STRING)
            errorAt(current(), "expected directive name inside 'location' block");

        parseLocationDirective(loc);
    }

    consume(TOKEN_RBRACE, "'}' to close 'location' block");
    srv.addLocation(loc);
}

void cfg::Parser::parseLocationDirective(cfg::Location& loc)
{
    const std::string key = current().getValue();
    const int directiveLine = current().getLine();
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
        parseRoot(loc, values);
    else if (key == KYWD_INDEX)
        parseIndex(loc, values);
    else if (key == KYWD_ERROR_PAGE)
        parseErrorPage(loc, values);
    else if (key == KYWD_ACCEPTED_METHODS)
        parseAcceptedMethods(loc, values);
    else if (key == KYWD_AUTO_INDEX)
        parseAutoIndex(loc, values);
    else if (key == KYWD_UPLOAD_PATH)
        parseUploadPath(loc, values);
    else if (key == KYWD_UPLOAD_ENABLE)
        parseUploadEnable(loc, values);
    else if (key == KYWD_CGI_PASS)
        parseCgi(loc, values, key);
    else if (key == KYWD_CGI_SCRIPT)
        parseCgi(loc, values, key);
    else if (key == KYWD_RETURN)
        parseRedirect(loc, values);
    else
        errorAt(current(), std::string("unknown directive '") + key + "' in 'location' block");
}


// =====================================
// ========== Directive Helpers =========
// =====================================

void cfg::Parser::parseRoot(cfg::Location& loc, const std::vector<std::string>& values)
{
    if (values.size() != 1)
        errorSimple("invalid number of arguments in 'root' directive");

    loc.setRoot(values[0]);
}

void cfg::Parser::parseIndex(cfg::Location& loc, const std::vector<std::string>& values)
{
    if (values.empty())
        errorSimple("missing argument in 'index' directive");

    // only the first is stored in location, but you may allow multiple
    loc.addIndex(values[0]);
}

void cfg::Parser::parseErrorPage(cfg::Location& loc, const std::vector<std::string>& values)
{
    if (values.size() != 2)
        errorSimple("invalid number of arguments in 'error_page' directive");

    int code = std::atoi(values[0].c_str());
    if (code < 100 || code > 599)
        errorSimple("invalid status code in 'error_page' directive");

    loc.addErrorPage(static_cast<unsigned short>(code), values[1]);
}

void cfg::Parser::parseAcceptedMethods(cfg::Location& loc, const std::vector<std::string>& values)
{
    if (values.empty())
        errorSimple("missing arguments in 'accepted_methods' directive");

    for (std::vector<std::string>::const_iterator it = values.begin();
         it != values.end(); ++it)
    {
        loc.addAcceptedMethod(*it);
    }
}

void cfg::Parser::parseAutoIndex(cfg::Location& loc, const std::vector<std::string>& values)
{
    if (values.size() != 1)
        errorSimple("invalid number of arguments in 'auto_index' directive");

    const std::string& val = values[0];
    if (val != "on" && val != "off")
        errorSimple("invalid value for 'auto_index' directive (expected 'on' or 'off')");

    loc.setAutoindex(val == "on");
}

void cfg::Parser::parseUploadPath(cfg::Location& loc, const std::vector<std::string>& values)
{
    if (values.size() != 1)
        errorSimple("invalid number of arguments in 'upload_path' directive");

    loc.setUploadPath(values[0]);
}

void cfg::Parser::parseUploadEnable(cfg::Location& loc, const std::vector<std::string>& values)
{
    if (values.size() != 1)
        errorSimple("invalid number of arguments in 'upload_enable' directive");

    const std::string& val = values[0];
    if (val != "on" && val != "off")
        errorSimple("invalid value for 'upload_enable' directive (expected 'on' or 'off')");

    loc.setUploadEnabled(val == "on");
}

void cfg::Parser::parseCgi(cfg::Location& loc,
    const std::vector<std::string>& values, const std::string& key)
{
    if (values.size() != 1)
        errorSimple("invalid number of arguments in '" + key + "' directive");

    if (key == KYWD_CGI_PASS)
        loc.setCgiPass(values[0]);
    else
        loc.setCgiScript(values[0]);
}

void cfg::Parser::parseRedirect(cfg::Location& loc,
    const std::vector<std::string>& values)
{
    if (values.size() != 2)
        errorSimple("invalid number of arguments in 'return' directive");

    int code = std::atoi(values[0].c_str());
    if (code < 300 || code > 399)
        errorSimple("invalid redirect code in 'return' directive");

    loc.setRedirectUrl(values[1]);
    loc.setHasRedirect(true);
}
