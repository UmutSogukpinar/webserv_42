#ifndef PARSER_HPP
# define PARSER_HPP

// ===== Standard includes =====
# include <string>
# include <vector>

// ===== Custom includes =====
# include "Token.hpp"

// ===== Forward declarations =====
namespace cfg
{
    class Config;
    class Server;
}

class Tokenizer;

# define KYWD_SERVER "server"
# define KYWD_LISTEN "listen"
# define KYWD_SERVER_NAME "server_name"
# define KYWD_ROOT "root"
# define KYWD_INDEX "index"
# define KYWD_ERROR_PAGE "error_page"

namespace cfg
{
    class Parser
    {
		private:
            const Tokenizer& tokenizer_;
            cfg::Config&     config_;
            const std::vector<Token>* toks_;
            size_t           pos_;

        public:
            Parser(cfg::Config& config, const Tokenizer& tokenizer);
            ~Parser();

        private:
            // Core
            void parse();
            void parseServerBlock();
            void parseServerDirective(cfg::Server& srv);

            // Directives
            void parseListen(cfg::Server& srv);
            void parseServerName(cfg::Server& srv);
            void parseRoot(cfg::Server& srv);
            void parseIndex(cfg::Server& srv);
            void parseErrorPage(cfg::Server& srv);

            // Helpers
            const Token& current() const;
            const Token& peek(size_t offset) const;
            bool match(TokenType type);
            void expect(TokenType expectedType, const char* const what);
            void consume(TokenType type, const char* const what);
            void consumeSemicolon(const char* directive_name);
            void skipTrivials(); // comments, EOF checks are handled by loop logic

            // Error handling
            void errorAt(const Token& t, const std::string& msg) const;
    };
}

#endif
