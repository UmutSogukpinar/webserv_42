#ifndef PARSER_HPP
# define PARSER_HPP

// ===== Standard includes =====
# include <string>
# include <vector>


// ===== Forward declarations =====
namespace cfg
{
    class Config;
    class Server;
}

class Token;
class Tokenizer;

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

            void parse();

        private:
            // Core
            void parseTopLevel();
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
            bool match(int type);
            void expect(int type, const char* what);
            void consume(int type, const char* what);
            void consumeSemicolon();
            void skipTrivials(); // comments, EOF checks are handled by loop logic


    };
}

#endif
