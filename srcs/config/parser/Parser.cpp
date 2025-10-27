#include "../../includes/cfg/parser/Parser.hpp"
#include "../../includes/cfg/parser/Tokenizer.hpp"
#include "../../includes/cfg/Config.hpp"
#include "../../includes/cfg/Server.hpp"
#include <stdexcept>
#include <cstdlib> // std::atoi
#include "utils.hpp"

// ===== Constructors & Destructor =====

cfg::Parser::Parser(cfg::Config& config, const Tokenizer& tokenizer)
    : tokenizer_(tokenizer), config_(config), toks_(0), pos_(0)
{
    parse();
}

cfg::Parser::~Parser()
{
}

// ===== Core parsing logic =====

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
        if (current().getType() == TOKEN_IDENTIFIER &&
            current().getValue() == KYWD_SERVER)
        {
            parseServerBlock();
            continue;
        }
        if (current().getType() == TOKEN_IDENTIFIER)
        {
            errorAt(current(), std::string("unknown directive ") + quote(current().getValue()));
        }
        else
        {
            errorAt(current(), std::string("unexpected ") + quote(current().getValue()));
        }
    }
}

void cfg::Parser::parseServerBlock()
{
    consume(TOKEN_IDENTIFIER, "\"server\"");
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
        if (current().getType() != TOKEN_IDENTIFIER)
            errorAt(current(), "unexpected token, expecting a directive");

        parseServerDirective(srv);
    }

    consume(TOKEN_RBRACE, "\"}\"");
    config_.addServer(srv);
}

// ===== Directive dispatch =====

void cfg::Parser::parseServerDirective(cfg::Server& srv)
{
    const std::string name = current().getValue();

    if (name == KYWD_LISTEN)
    {
        parseListen(srv);
        return ;
    }
    if (name == KYWD_SERVER_NAME)
    {
        parseServerName(srv);
        return ;
    }
    if (name == KYWD_ROOT)
    {
        parseRoot(srv);
        return ;
    }
    if (name == KYWD_INDEX)
    {
        parseIndex(srv);
        return ;
    }
    if (name == KYWD_ERROR_PAGE)
    {
        parseErrorPage(srv);
        return ;
    }
    if (name == "location")
    {
        // TODO: Implement location parsing
        errorAt(current(), std::string("directive ") + quote("location") + " is not implemented yet");
    }

    errorAt(current(), std::string("unknown directive ") + quote(name));
}

// ===== Individual directive parsers =====

void cfg::Parser::parseListen(cfg::Server& srv)
{
    consume(TOKEN_IDENTIFIER, "\"listen\"");

    if (current().getType() != TOKEN_NUMBER)
        errorAt(current(), "invalid number of arguments in \"listen\" directive");

    const int port = std::atoi(current().getValue().c_str());
    if (port < 0 || port > 65535)
        errorAt(current(), "invalid port in \"listen\" directive");

    ++pos_;
    srv.addListen("0.0.0.0", static_cast<unsigned short>(port));
    consumeSemicolon("listen");
}

void cfg::Parser::parseServerName(cfg::Server& srv)
{
    consume(TOKEN_IDENTIFIER, "\"server_name\"");

    bool seen = false;
    while (current().getType() == TOKEN_STRING || current().getType() == TOKEN_IDENTIFIER)
    {
        srv.setServerName(current().getValue());
        ++pos_;
        seen = true;
    }
    if (!seen)
        errorAt(current(), "invalid number of arguments in \"server_name\" directive");

    consumeSemicolon("server_name");
}

void cfg::Parser::parseRoot(cfg::Server& srv)
{
    consume(TOKEN_IDENTIFIER, "\"root\"");

    if (current().getType() != TOKEN_STRING)
        errorAt(current(), "invalid number of arguments in \"root\" directive");

    srv.setRoot(current().getValue());
    ++pos_;
    consumeSemicolon("root");
}

void cfg::Parser::parseIndex(cfg::Server& srv)
{
    consume(TOKEN_IDENTIFIER, "\"index\"");

    bool seen = false;
    while (current().getType() == TOKEN_STRING || current().getType() == TOKEN_IDENTIFIER)
    {
        srv.setIndex(current().getValue());
        ++pos_;
        seen = true;
    }
    if (!seen)
        errorAt(current(), "invalid number of arguments in \"index\" directive");

    consumeSemicolon("index");
}

void cfg::Parser::parseErrorPage(cfg::Server& srv)
{
    consume(TOKEN_IDENTIFIER, "\"error_page\"");

    if (current().getType() != TOKEN_NUMBER)
        errorAt(current(), "invalid number of arguments in \"error_page\" directive");

    const int code = std::atoi(current().getValue().c_str());
    if (code < 100 || code > 599)
        errorAt(current(), "invalid status code in \"error_page\" directive");

    ++pos_;

    if (current().getType() != TOKEN_STRING)
        errorAt(current(), "invalid number of arguments in \"error_page\" directive");

    const std::string path = current().getValue();
    ++pos_;

    srv.addErrorPage(static_cast<unsigned short>(code), path);
    consumeSemicolon("error_page");
}