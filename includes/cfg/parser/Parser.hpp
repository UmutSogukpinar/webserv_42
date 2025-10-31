#ifndef PARSER_HPP
# define PARSER_HPP

// ===== Standard includes =====

# include <string>
# include <vector>

// ===== Custom includes =====

# include "Token.hpp"
# include "cfg/Config.hpp"

class Tokenizer;

// ===== Directive keywords =====

# define KYWD_SERVER         "server"
# define KYWD_LISTEN         "listen"
# define KYWD_SERVER_NAME    "server_name"
# define KYWD_ROOT           "root"
# define KYWD_INDEX          "index"
# define KYWD_ERROR_PAGE     "error_page"

// ===== Directive keywords for Location =====

# define KYWD_CGI_PASS          "cgi_pass"
# define KYWD_CGI_SCRIPT        "cgi_script"
# define KYWD_UPLOAD_PATH       "upload_path"
# define KYWD_ACCEPTED_METHODS  "accepted_methods"
# define KYWD_AUTO_INDEX        "auto_index"
# define KYWD_UPLOAD_ENABLE     "upload_enable"
# define KYWD_RETURN            "return"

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
            void parseLocationBlock(cfg::Server& srv);
            void parseLocationDirective(cfg::Location& loc);

            // ===== Directive handlers =====

            void parseListen(cfg::Server& srv,
                const std::vector<std::string>& values,
                const Token& token);
            void parseServerName(cfg::Server& srv,
                const std::vector<std::string>& values,
                const Token& token);
            void parseIndexes(cfg::Server& srv,
                const std::vector<std::string>& values,
                const Token& token);
            void parseRoot(cfg::Server& srv,
                const std::vector<std::string>& values,
                const Token& token);
            void parseErrorPage(cfg::Server& srv,
                const std::vector<std::string>& values,
                const Token& token);

            // ===== Directive handlers for Location =====

            void parseRoot(cfg::Location& loc,
                const std::vector<std::string>& values);
            void parseCgi(cfg::Location& loc,
                const std::vector<std::string>& values,
                const std::string& key);
            void parseUploadPath(cfg::Location& loc,
                const std::vector<std::string>& values);
            void parseErrorPage(cfg::Location& loc,
                const std::vector<std::string>& values);
            void parseAcceptedMethods(cfg::Location& loc,
                const std::vector<std::string>& values);
            void parseAutoIndex(cfg::Location& loc,
                const std::vector<std::string>& values);
            void parseIndex(cfg::Location& loc,
                const std::vector<std::string>& values);
            void parseUploadEnable(cfg::Location& loc,
                const std::vector<std::string>& values);
            void parseRedirect(cfg::Location& loc,
                const std::vector<std::string>& values);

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
