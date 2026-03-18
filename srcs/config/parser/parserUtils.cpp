// ===== Standard includes =====
#include <stdexcept>
#include <sstream>

// ===== Custom includes =====
#include "../../../includes/config/parser/Parser.hpp"
#include "../../../includes/config/parser/Tokenizer.hpp"
#include "../../../includes/utils/utils.hpp"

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
        errorAt(current(), std::string("expecting \"") + what + "\"");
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
    while (isType(TOKEN_COMMENT)) ++pos_;
}

/**
 * @brief Check whether the current token matches the given type.
 *
 * @param type Token type to check.
 *
 * @return true If the current token type matches; false otherwise.
 */
bool cfg::Parser::isType(TokenType type) const
{
    return (current().getType() == type);
}

/**
 * @brief Check whether the current token value matches the given string.
 *
 * @param val String value to compare with the current token.
 *
 * @return true If the current token value matches; false otherwise.
 */
bool cfg::Parser::isValue(const std::string& val) const
{
    return (current().getValue() == val);
}

/**
 * @brief Check whether the current token is on the given line.
 *
 * @param line Line number to compare with the current token.
 *
 * @return true If the current token is on the given line; false otherwise.
 */
bool cfg::Parser::isLine(size_t line) const
{
    return (current().getLine() == line);
}
