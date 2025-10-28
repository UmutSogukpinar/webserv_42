#ifndef PARSER_HPP
# define PARSER_HPP

// ===== Standard includes =====
# include <string>
# include <vector>

// ===== Custom includes =====
# include "Token.hpp"
# include "cfg/Config.hpp"

// ===== Forward declarations =====
namespace cfg
{
    class Server;
}

class Tokenizer;

// ===== Directive keywords =====
# define KYWD_SERVER         "server"
# define KYWD_LISTEN         "listen"
# define KYWD_SERVER_NAME    "server_name"
# define KYWD_ROOT           "root"
# define KYWD_INDEX          "index"
# define KYWD_ERROR_PAGE     "error_page"

namespace cfg
{
    class Parser
    {
        private:
            const Tokenizer&              tokenizer_;
            cfg::Config                   config_;
            const std::vector<Token>*     toks_;
            size_t                        pos_;

        public:
            // ===== Constructors & Destructor =====
            Parser(const Tokenizer& tokenizer);
            ~Parser();


            // ===== Getters =====
            const cfg::Config& getConfig() const;

        private:
            // ===== Core parsing logic =====
            void parse();
            void parseServerBlock();
            void parseServerDirective(cfg::Server& srv);

            // ===== Directive handlers =====
            void parseListen(cfg::Server& srv, const std::vector<std::string>& values);
            void parseRoot(cfg::Server& srv, const std::vector<std::string>& values);
            void parseErrorPage(cfg::Server& srv, const std::vector<std::string>& values);

            // ===== Helpers =====
            const Token& current() const;
            const Token& peek(size_t offset) const;
            bool match(TokenType type);
            void consume(TokenType type, const std::string& what);
            void consumeSemicolon(const std::string& directive);
            void skipTrivials();

            // ===== Error handling =====
            void errorAt(const Token& t, const std::string& msg) const;
    };
}

#endif
