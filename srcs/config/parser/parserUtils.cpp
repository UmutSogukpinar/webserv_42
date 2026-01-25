#include <stdexcept>
#include <sstream>

#include "../../includes/config/parser/Parser.hpp"
#include "../../includes/config/parser/Tokenizer.hpp"
#include "utils.hpp"

/**
 * @brief Report a parsing error at the given token.
 * 
 * @param t (const Token&): The token where the error occurred.
 * @param msg (const std::string&): The error message.
 * 
 * @throws std::runtime_error always.
 **/
void cfg::Parser::errorAt(const Token& t, const std::string& msg) const
{
    const std::string fname = tokenizer_.getFileName();

    throw std::runtime_error(
        msg
        + " in " + fname
        + ":" + toStr(t.getLine())
        + ":" + toStr(t.getColumn())
    );
}

/**
 * @brief Get the current token.
 * 
 * @return (const Token&): The current token.
 **/
const Token& cfg::Parser::current() const
{
    return ((*toks_)[pos_]);
}

/**
 * @brief Peek ahead at a token by an offset.
 * 
 * @param offset (size_t): The number of tokens to look ahead.
 * @return (const Token&): The token at the given offset.
 **/
const Token& cfg::Parser::peek(size_t offset) const
{
    const size_t i = pos_ + offset;
    return ((*toks_)[i]);
}

/**
 * @brief Consume a token of the expected type.
 * 
 * @param type (TokenType): The expected token type.
 * @param what (const std::string&): A description of what is expected (for error messages).
 * 
 * @throws std::runtime_error if the current token does not match the expected type.
 **/
void cfg::Parser::consume(TokenType type, const std::string& what)
{
    if (current().getType() != type)
        errorAt(current(), std::string("expecting ") + what);
    ++pos_;
}

/**
 * @brief Consume a semicolon token.
 * 
 * @param directive (const std::string&): The name of the directive being processed (for error messages).
 * 
 * @throws std::runtime_error if the current token is not a semicolon.
 **/
void cfg::Parser::consumeSemicolon(const std::string& directive)
{
    if (current().getType() != TOKEN_SEMICOLON)
        errorAt(current(),
            std::string("directive ") + quote(directive)
            + " is not terminated by \";\"");
    ++pos_;
}

/**
 * @brief Skip trivial tokens like comments.
 **/
void cfg::Parser::skipTrivials()
{
    while (current().getType() == TOKEN_COMMENT)
        ++pos_;
}

/**
 * @brief Check whether the current token matches the given type.
 *
 * Performs a non-consuming check against the current token.
 * The parser position is NOT advanced.
 *
 * @param type Token type to check.
 *
 * @return true If the current token type matches; false otherwise.
 */
bool cfg::Parser::is(TokenType type) const
{
    return (current().getType() == type);
}

