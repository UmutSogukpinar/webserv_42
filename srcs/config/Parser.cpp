#include "../../includes/cfg/parser/Parser.hpp"
#include "../../includes/cfg/parser/Token.hpp"
#include "../../includes/cfg/parser/Tokenizer.hpp"
#include "../../includes/cfg/Config.hpp"
#include "../../includes/cfg/Server.hpp"
#include <stdexcept>
#include <cstdlib> // std::atoi

// ===== ctor / dtor =====

cfg::Parser::Parser(cfg::Config& config, const Tokenizer& tokenizer)
    : tokenizer_(tokenizer), config_(config), toks_(0), pos_(0)
{
}

cfg::Parser::~Parser() {}

// ===== public =====

void cfg::Parser::parse()
{
    toks_ = &tokenizer_.getTokens();
    pos_ = 0;
    parseTopLevel();
}

// ===== core =====

void cfg::Parser::parseTopLevel()
{
    while (current().getType() != TOKEN_EOF)
    {
        if (current().getType() == TOKEN_COMMENT)
        {
            ++pos_;
            continue;
        }

        if (current().getType() == TOKEN_IDENTIFIER &&
            current().getValue() == "server")
        {
            parseServerBlock();
            continue;
        }

        throw std::runtime_error("Unexpected token at top-level (expected 'server').");
    }
}

void cfg::Parser::parseServerBlock()
{
    // 'server' already at current
    consume(TOKEN_IDENTIFIER, "server");
    consume(TOKEN_LBRACE, "'{' after server");

    cfg::Server srv;

    while (current().getType() != TOKEN_RBRACE)
    {
        if (current().getType() == TOKEN_EOF)
        {
            throw std::runtime_error("Unclosed 'server' block.");
        }
        if (current().getType() == TOKEN_COMMENT)
        {
            ++pos_;
            continue;
        }
        if (current().getType() != TOKEN_IDENTIFIER)
        {
            throw std::runtime_error("Expected directive inside 'server' block.");
        }
        parseServerDirective(srv);
    }

    consume(TOKEN_RBRACE, "'}' to close server block");
    config_.addServer(srv);
}

void cfg::Parser::parseServerDirective(cfg::Server& srv)
{
    const std::string name = current().getValue();

    if (name == "listen")
    {
        parseListen(srv);
        return;
    }
    if (name == "server_name")
    {
        parseServerName(srv);
        return;
    }
    if (name == "root")
    {
        parseRoot(srv);
        return;
    }
    if (name == "index")
    {
        parseIndex(srv);
        return;
    }
    if (name == "error_page")
    {
        parseErrorPage(srv);
        return;
    }
    if (name == "location")
    {
        // TODO: implement location parser
        throw std::runtime_error("`location` is not implemented yet.");
    }

    throw std::runtime_error("Unknown directive in server block: " + name);
}

// ===== directives =====

void cfg::Parser::parseListen(cfg::Server& srv)
{
    consume(TOKEN_IDENTIFIER, "'listen'");
    if (current().getType() != TOKEN_NUMBER)
        throw std::runtime_error("Expected port number after 'listen'.");

    const int port = std::atoi(current().getValue().c_str()); // TODO: implement custom stoi
    if (port < 0 || port > 65535)
        throw std::runtime_error("Invalid port range in 'listen'.");

    ++pos_;
    srv.addListen("0.0.0.0", static_cast<unsigned short>(port));
    consumeSemicolon();
}

void cfg::Parser::parseServerName(cfg::Server& srv)
{
    consume(TOKEN_IDENTIFIER, "'server_name'");

    // Allow one or more strings before ';'
    bool seen = false;
    while (current().getType() == TOKEN_STRING || current().getType() == TOKEN_IDENTIFIER)
    {
        srv.setServerName(current().getValue()); // adapt if you want multiple names list
        ++pos_;
        seen = true;
    }
    if (!seen)
        throw std::runtime_error("Expected name after 'server_name'.");

    consumeSemicolon();
}

void cfg::Parser::parseRoot(cfg::Server& srv)
{
    consume(TOKEN_IDENTIFIER, "'root'");
    if (current().getType() != TOKEN_STRING)
        throw std::runtime_error("Expected path string after 'root'.");
    srv.setRoot(current().getValue());
    ++pos_;
    consumeSemicolon();
}

void cfg::Parser::parseIndex(cfg::Server& srv)
{
    consume(TOKEN_IDENTIFIER, "'index'");
    // Allow one or more strings (index candidates)
    bool seen = false;
    while (current().getType() == TOKEN_STRING || current().getType() == TOKEN_IDENTIFIER)
    {
        srv.setIndex(current().getValue()); // adapt to vector if you store many
        ++pos_;
        seen = true;
    }
    if (!seen)
        throw std::runtime_error("Expected index file after 'index'.");
    consumeSemicolon();
}

void cfg::Parser::parseErrorPage(cfg::Server& srv)
{
    consume(TOKEN_IDENTIFIER, "'error_page'");

    if (current().getType() != TOKEN_NUMBER)
        throw std::runtime_error("Expected status code after 'error_page'.");

    const int code = std::atoi(current().getValue().c_str());
    if (code < 100 || code > 599)
        throw std::runtime_error("Invalid HTTP status code in 'error_page'.");

    ++pos_;

    if (current().getType() != TOKEN_STRING)
        throw std::runtime_error("Expected path after 'error_page <code>'.");

    const std::string path = current().getValue();
    ++pos_;

    srv.addErrorPage(static_cast<unsigned short>(code), path);
    consumeSemicolon();
}

// ===== helpers =====

const Token& cfg::Parser::current() const
{
    return ((*toks_)[pos_]);
}

const Token& cfg::Parser::peek(size_t offset) const
{
    const size_t i = pos_ + offset;
    return ((*toks_)[i]);
}

bool cfg::Parser::match(int type)
{
    if (current().getType() == type)
    {
        ++pos_;
        return (true);
    }
    return (false);
}

void cfg::Parser::expect(int type, const char* what)
{
    if (current().getType() != type)
        throw std::runtime_error(std::string("Expected ") + what + ".");
}

void cfg::Parser::consume(int type, const char* what)
{
    expect(type, what);
    ++pos_;
}

void cfg::Parser::consumeSemicolon()
{
    consume(TOKEN_SEMICOLON, "';'");
}

void cfg::Parser::skipTrivials()
{
    while (current().getType() == TOKEN_COMMENT)
        ++pos_;
}
