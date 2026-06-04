#ifndef TOKENIZER_HPP
# define TOKENIZER_HPP

// ===== Built-in includes =====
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

        private:
        
        // ============= utils of getNextToken() =============

        void skipIgnoredTokens();
        bool isWordStart(char c) const;
        Token tokenizeQuotedString();
        Token tokenizeWordToken();
        Token tokenizeUnknownToken();

        // ============== utils of parseString() ==============

        bool isEscapedQuote() const;
        void advanceBy(size_t n);
        std::string extractString(size_t start) const;
        void consumeClosingQuote();
        void consumeStringContent();
        void throwNewlineInStringError() const;
        void throwUnterminatedStringError() const;


};

#endif