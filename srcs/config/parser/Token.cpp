// ===== Standard includes =====
#include <sstream>

// ===== Custom includes =====
#include "Token.hpp"

// ========= Constructors & Destructor =========

Token::Token() : value_(""), line_(0), column_(0), type_(TOKEN_EOF) {}

Token::Token(TokenType type, const std::string& value, int line, int column)
    : value_(value), line_(line), column_(column), type_(type) {}

Token::Token(const Token& other)
    : value_(other.value_), line_(other.line_),
        column_(other.column_), type_(other.type_) {}


Token::~Token() {}

// Assignment operator
Token& Token::operator=(const Token& other)
{
    if (this != &other)
    {
        value_  = other.value_;
        line_   = other.line_;
        column_ = other.column_;
        type_   = other.type_;
    }

    return (*this);
}

// ============= Getters =============


TokenType Token::getType() const
{
    return (type_);
}

const std::string& Token::getValue() const
{
    return (value_);
}

int Token::getLine() const
{
    return (line_);
}

int Token::getColumn() const
{
    return (column_);
}

// toString method for debugging
std::string Token::toString() const
{
    std::string typeStr;
    switch (type_)
    {
        case TOKEN_IDENTIFIER:
            typeStr = "IDENTIFIER";
            break;
        case TOKEN_NUMBER:
            typeStr = "NUMBER";
            break;
        case TOKEN_STRING:
            typeStr = "STRING";
            break;
        case TOKEN_LBRACE:
            typeStr = "LBRACE";
            break;
        case TOKEN_RBRACE:
            typeStr = "RBRACE";
            break;
        case TOKEN_SEMICOLON:
            typeStr = "SEMICOLON"; 
            break;
        case TOKEN_COMMENT:
            typeStr = "COMMENT";
            break;
        case TOKEN_EOF:
            typeStr = "EOF";
            break;
        default:
            typeStr = "UNKNOWN";
            break;
    }

    std::ostringstream oss;
    oss << "[Token] Type: " << typeStr
    << ", Value: \"" << value_ << "\""
    << ", Line: " << line_
    << ", Column: " << column_;
    
    return (oss.str());
}

// Comparison operator for testing
bool Token::operator==(const Token& other) const
{
    return (type_ == other.type_ &&
            value_ == other.value_ &&
            line_ == other.line_ &&
            column_ == other.column_);
}
