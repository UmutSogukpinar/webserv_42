// * ===== Standard includes =====
#include <stdexcept>
#include <fstream>

// * ===== Custom includes =====
#include "config/parser/Tokenizer.hpp"
#include "utils.hpp"

// External log stream declarations
extern std::ofstream g_accessLog;

// * ========= Constructors & Destructor =========

// Default constructor
Tokenizer::Tokenizer() : tokens_(), input_(""),
                    pos_(0), line_(1), column_(1) {}

// Parameterized constructor
Tokenizer::Tokenizer(const std::string& input, const std::string& filename)
    : tokens_(), input_(input), filename_(filename),
        pos_(0), line_(1), column_(1)
{
    g_accessLog << INFO
                << " Starting tokenization of input\n" 
                << std::endl;
    while (hasNext())
        tokens_.push_back(getNextToken());
    g_accessLog << "\n" << INFO
                << " Tokenization completed. Total tokens: " 
                << tokens_.size()
                << '\n' << std::endl;
    tokens_.push_back(Token(TOKEN_EOF, "", line_, column_));
    g_accessLog << this->toString();
}

// Copy constructor
Tokenizer::Tokenizer(const Tokenizer& other)
    : tokens_(other.tokens_), input_(other.input_),
        pos_(other.pos_), line_(other.line_), column_(other.column_) {}

// Destructor
Tokenizer::~Tokenizer() {}

// Assignment operator
Tokenizer& Tokenizer::operator=(const Tokenizer& other)
{
    if (this != &other)
    {
        filename_ = other.filename_;
        tokens_ = other.tokens_;
        input_ = other.input_;
        pos_ = other.pos_;
        line_ = other.line_;
        column_ = other.column_;
    }

    return (*this);
}

// TODO: change to debubPrint function
// toString method for debug
std::string Tokenizer::toString() const
{
    std::string result;
    std::vector<Token>::const_iterator token = tokens_.begin();

    for (; token != tokens_.end(); ++token)
    {
        result += token->toString() + "\n";
    }

    return (result);
}

// * ============= Getters =============

const std::vector<Token>& Tokenizer::getTokens() const
{
    return (tokens_);
}

const std::string& Tokenizer::getFileName() const
{
    return (filename_);
}

// * ============= Methods =============

/**
* @brief Check if there are more tokens to process.
*
* @return (bool) True if more tokens are available, false otherwise.     
**/
bool Tokenizer::hasNext() const
{
    return (pos_ < input_.size());
}

/**
 * @brief Checks whether the given character is a syntax symbol.
 *
 * @param c (char): The character to be checked.
 * 
 * @return true if the character is a symbol, false otherwise.
 */
static bool isSymbol(char c)
{
    return (
        c == '{' || c == '}' ||
        c == ';' || c == '=' ||
        c == ','
    );
}

/**
* @brief Get the next token from the input string.
*
* @details
* - Skips whitespace and comments.
* - Identifies and returns tokens for identifiers,
*   numbers, strings, and symbols.
* - Updates line and column counters for accurate token positioning.
* 
* @return (Token): The next token.
**/
Token Tokenizer::getNextToken()
{
    g_accessLog << "[LEXER] "
                << "Processing token at line " 
                << line_ << ", column " 
                << column_ << std::endl;

    while (hasNext())
    {
        char currentChar = input_[pos_];

        // Skip whitespace
        if (std::isspace(static_cast<unsigned char>(currentChar)))
        {
            skipWhitespace();
            continue;
        }

        // Handle comments
        if (currentChar == '#')
        {
            skipComment();
            continue;
        }

        // Handle quoted strings
        if (currentChar == '"')
        {
            std::string str = parseString();
            return (Token(
				TOKEN_STRING, 
				str,
				line_,
				column_ - str.size() - 2)); // exclude quotes
        }

        // Handle Symbols
        if (isSymbol(currentChar))
            return (tokenizeSymbols(currentChar));
        
        // Handle generic words
        // Includes directives, paths, numbers, filenames, etc.
        if (!std::isspace(static_cast<unsigned char>(currentChar)) &&
			!isSymbol(currentChar) && currentChar != '#' && currentChar != '"')
        {
            std::string word = parseWord();
            return (Token(TOKEN_STRING, word, line_, column_ - word.size()));
        }

        // Unknown character
        pos_++;
        column_++;

        return (Token(
			TOKEN_UNKNOWN,
			std::string(1, currentChar),
            line_,
			column_ - 1)
		);
    }

    return (Token(
		TOKEN_EOF, 
		"", 
		line_, 
		column_)
	);
}

// * ============= Private Methods =============

/**
 * @brief Parse a generic word (directive name, argument, path, or number).
 *
 * @details
 * - Stops at whitespace, symbols, or comment start.
 * - Treats all characters as part of the same token
 *   until a separator is found.
 *
 * @return (string): Parsed word.
 **/
std::string Tokenizer::parseWord()
{
    size_t start = pos_;

    while (hasNext())
    {
        char c = input_[pos_];
        if (std::isspace(static_cast<unsigned char>(c)) ||
        	isSymbol(c) || c == '#' || c == '"')
        {
            break;
        }
        pos_++;
        column_++;
    }

    return (input_.substr(start, pos_ - start));
}

/**
* @brief Skip whitespace characters and update line/column counters.
*
* @return void
**/
void Tokenizer::skipWhitespace()
{
    while (hasNext() && std::isspace(static_cast<unsigned char>(input_[pos_])))
    {
        if (input_[pos_] == '\n')
        {
            line_++;
            column_ = 1;
        }
        else
            column_++;
        
        pos_++;
    }
}

/**
* @brief Skip comments starting with '#' until the end of the line.
*
* @return void
**/
void Tokenizer::skipComment()
{
    while (hasNext() && input_[pos_] != '\n')
    {
        pos_++;
        column_++;
    }

    if (hasNext() && input_[pos_] == '\n')
    {
        pos_++;
        line_++;
        column_ = 1;
    }
}

/**
* @brief Parse a string enclosed in double quotes.
*
* @details
* - Handles escaped quotes within the string.
* - Advances the position past the closing quote.
*
* @throws
* - std::runtime_error if the string is unterminated or contains a newline.
*""
* @return (std::string): The parsed string without quotes.
**/
std::string Tokenizer::parseString()
{
    pos_++;
    column_++;
    size_t start = pos_;

    while (hasNext() && input_[pos_] != '"')
    {
        if (input_[pos_] == '\n')
        {
            std::string error_msg = "Newline in string literal starting at line" +
                std::string(SPACE) + toStr(line_) + ", column " + toStr(column_);
            throw std::runtime_error(error_msg);
        }

        // Handle escaped quotes
        if (input_[pos_] == '\\' && pos_ + 1 < input_.size()
            && input_[pos_ + 1] == '"')
        {
            pos_ += 2;
            column_ += 2;
            continue;
        }

        pos_++;
        column_++;
    }

    if (!hasNext() || input_[pos_] != '"')
    {
        std::string error_msg = "Unterminated string starting at line " + toStr(line_) +
            ", column " + toStr(column_);
        throw std::runtime_error(error_msg);
    }


    std::string str = input_.substr(start, pos_ - start);

    if (hasNext() && input_[pos_] == '"')
    {
        pos_++;
        column_++;
    }

    return (str);
}

/**
 * @brief Tokenize single-character symbols.
 * 
 * @details
 * - Recognizes symbols like '{', '}', ';', '=', and ','.
 * - Advances the position and column counters.
 * 
 * @param currentChar The current character to tokenize.
 * 
 * @return (Token): The corresponding token for
 * the symbol, or TOKEN_UNKNOWN for unrecognized characters.
 **/ 
Token Tokenizer::tokenizeSymbols(char currentChar)
{
    pos_++;
    column_++;

    switch (currentChar)
    {
        case '{':
            return (Token(
				TOKEN_LBRACE,
				"{",
				line_,
				column_ - 1)
			);
        case '}':
            return (Token(
				TOKEN_RBRACE,
				"}",
				line_,
				column_ - 1)
			);
        case ';':
            return (Token(
				TOKEN_SEMICOLON,
				";",
				line_,
				column_ - 1));
        case '=':
            return (Token(
				TOKEN_EQUAL,
				"=",
				line_,
				column_ - 1));
        case ',':
            return (Token(
				TOKEN_COMMA,
				",",
				line_,
				column_ - 1));
        default:
            return (Token(
				TOKEN_UNKNOWN,
                std::string(1, currentChar), 
				line_, 
				column_ - 1));
    }
}
