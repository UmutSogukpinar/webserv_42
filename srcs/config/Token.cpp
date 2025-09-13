#include "Token.hpp"

// ========= Constructors & Destructor =========

Token::Token() : type_(TOKEN_EOF), value_(""), line_(0), column_(0) {}

Token::Token(TokenType type_, const std::string& value_, int line, int column)
    : type_(type_), value_(value_),
        line_(line), column_(column) {}

Token::Token(const Token& other)
    : type_(other.type_), value_(other.value_),
        line_(other.line_), column_(other.column_) {}

Token::~Token() {}

// Assignment operator
Token& Token::operator=(const Token& other)
{
    if (this != &other)
    {
        type_ = other.type_;
        value_ = other.value_;
        line_ = other.line_;
        column_ = other.column_;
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

    return ("[Token] Type: " + typeStr + ", Value: \"" + value_ +
            "\", Line: " + std::to_string(line_) +
            ", Column: " + std::to_string(column_));
}

// Comparison operator for testing
bool Token::operator==(const Token& other) const
{
    return (type_ == other.type_ &&
            value_ == other.value_ &&
            line_ == other.line_ &&
            column_ == other.column_);
}
