#include <stdexcept>
#include <sstream>

#include "../../includes/cfg/parser/Parser.hpp"
#include "../../includes/cfg/parser/Tokenizer.hpp"
#include "utils.hpp"

// ===== helpers =====

void cfg::Parser::errorAt(const Token& t, const std::string& msg) const
{
    std::ostringstream oss;
    const std::string fname = tokenizer_.getFileName();

    oss << "nginx: [emerg] " << msg
        << " in " << fname
        << ":" << t.getLine() << ":" << t.getColumn();

    throw std::runtime_error(oss.str());
}

const Token& cfg::Parser::current() const
{
    return ((*toks_)[pos_]);
}

const Token& cfg::Parser::peek(size_t offset) const
{
    const size_t i = pos_ + offset;
    return ((*toks_)[i]);
}

bool cfg::Parser::match(TokenType type)
{
    if (current().getType() == type)
    {
        ++pos_;
        return (true);
    }
    return (false);
}

void cfg::Parser::consume(TokenType type, const std::string& what)
{
    if (current().getType() != type)
        errorAt(current(), std::string("expecting ") + what);
    ++pos_;
}

void cfg::Parser::consumeSemicolon(const std::string& directive)
{
    if (current().getType() != TOKEN_SEMICOLON)
        errorAt(current(),
            std::string("directive ") + quote(directive)
            + " is not terminated by \";\"");
    ++pos_;
}

void cfg::Parser::skipTrivials()
{
    while (current().getType() == TOKEN_COMMENT)
        ++pos_;
}
