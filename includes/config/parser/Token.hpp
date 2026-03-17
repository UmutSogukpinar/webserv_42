#ifndef TOKEN_HPP
# define TOKEN_HPP

// ===== Standard includes =====
# include "string"

enum TokenType
{
    TOKEN_STRING,       // "string" literals
    TOKEN_LBRACE,       // {
    TOKEN_RBRACE,       // }
    TOKEN_SEMICOLON,    // ;
    TOKEN_COMMENT,      // # ...
    TOKEN_EQUAL,        // =
    TOKEN_COMMA,        // ,
    TOKEN_EOF,          // End of file/input
    TOKEN_UNKNOWN       // Any unrecognized token
};

class Token
{
    private:

        std::string value_;
        size_t       line_;
        size_t       column_;
        TokenType   type_;

    public:

        // ========= Constructors & Destructor =========

        Token();
        Token(TokenType type, const std::string& value, int line, int column);
        Token(const Token& other);
        ~Token();

        // Assignment operator
        Token& operator=(const Token& other);


        // ============= Getters =============

        TokenType getType() const;
        const std::string& getValue() const;
        size_t getLine() const;
        size_t getColumn() const;

        // toString method for debugging
        std::string toString() const;

        // Comparison operator for testing
        bool operator==(const Token& other) const;

};

# endif