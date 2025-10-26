#ifndef TOKEN_HPP
# define TOKEN_HPP

// ===== Standard includes =====
# include "string"

enum TokenType
{
    TOKEN_IDENTIFIER,   // server, listen, location, root, index, error_page...
    TOKEN_NUMBER,       // 80, 443, 404, 500...
    TOKEN_STRING,       // ./public, index.html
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
        int         line_;
        int         column_;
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
        int getLine() const;
        int getColumn() const;

        // toString method for debugging
        std::string toString() const;

        // Comparison operator for testing
        bool operator==(const Token& other) const;

};

# endif