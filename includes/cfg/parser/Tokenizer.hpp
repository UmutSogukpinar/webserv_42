#ifndef TOKENIZER_HPP
# define TOKENIZER_HPP

// ===== Standard includes =====

# include "string"
# include "vector"

// ===== Custom includes =====

# include "Token.hpp"

class Tokenizer
{
    private:

        std::vector<Token>  tokens_;
        std::string         input_;
        std::string         filename_;
        size_t              pos_;
        int                 line_;
        int                 column_;

        // ============= Methods =============

        void skipWhitespace();
        void skipComment();
        std::string parseIdentifier();
        std::string parseNumber();
        std::string parseString();
        std::string parseWord();
        Token tokenizeSymbols(char currentChar);

    public:

        // ========= Constructors & Destructor =========

        Tokenizer();
        Tokenizer(const std::string& input, const std::string& filename);
        Tokenizer(const Tokenizer& other);
        ~Tokenizer();

        // Assignment operator
        Tokenizer& operator=(const Tokenizer& other);

        // toString method for debugging
        std::string toString() const;

        // ============= Getters =============

        const std::vector<Token>& getTokens() const;
        const std::string& getFileName() const;

        // ============= Methods =============
        bool hasNext() const;
        Token getNextToken();
};

#endif