#ifndef PARSER_HPP
# define PARSER_HPP

// ===== Standard includes =====

# include <string>
# include <vector>

// ===== Custom includes =====

# include "Token.hpp"
# include "../config/Config.hpp"

class Tokenizer; // ? is necessary

// ===== Directive keywords =====

# define KYWD_SERVER		"server"
# define KYWD_LISTEN		"listen"
# define KYWD_SERVER_NAME	"server_name"
# define KYWD_ROOT			"root"
# define KYWD_INDEX			"index"
# define KYWD_CMBS			"client_max_body_size"
# define KYWD_ERROR_PAGE	"error_page"
# define KYWD_LOCATION		"location"

// ===== Directive keywords for Location =====

# define KYWD_CGI_PASS          "cgi_pass"
# define KYWD_CGI_SCRIPT        "cgi_script"
# define KYWD_UPLOAD_PATH       "upload_path"
# define KYWD_ACCEPTED_METHODS  "allowed_methods"
# define KYWD_AUTO_INDEX        "autoindex"
# define KYWD_UPLOAD_ENABLE     "upload_enable"
# define KYWD_RETURN            "return"

namespace cfg
{
    class Parser
    {
        private:

            // ===== Attributes =====

            cfg::Config&                  config_;
            const Tokenizer&              tokenizer_;
            const std::vector<Token>*     toks_;
            size_t                        pos_;
            std::string                   file_;

        public:

            // ===== Constructors & Destructor =====

            Parser(Config& config, const Tokenizer& tokenizer);
            ~Parser();

            // ===== Getters =====

            const Config& getConfig() const;
            const std::string& getFile() const;

            // ===== Error handling =====
            void errorAt(const Token& t, const std::string& msg) const;

        private:
            // ===== Core parsing logic =====

            void parse();
            void parseServerBlock();
            void parseServerDirective(cfg::Server& srv);
            void parseLocationBlock(
                Server& srv, 
                std::vector<std::string> values,
                const Token& token
            );
            void parseLocationDirective(cfg::Location& loc);

            // ===== Directive handlers =====
            
            void dispatchServerDirective(
                const std::string & key,
                cfg::Server & server,
                const std::vector<std::string> & values,
                const Token & token
            );

            void dispatchLocationDirective(
                const std::string & key,
                cfg::Location & location,
                const std::vector<std::string> & values,
                const Token & token
            );

            void parseListen(
                Server& srv,
                const std::vector<std::string>& values,
                const Token& token
            );
            void parseServerName(
                cfg::Server& srv,
                const std::vector<std::string>& values,
                const Token& token
            );
			void parseCMBS(
                Server& srv,
                const std::vector<std::string>& values,
                const Token& token
            );
            void parseIndexes(
                ADirectiveBlocks& directive,
                const std::vector<std::string>& values,
                const Token& token
            
            );
            void parseRoot(
                ADirectiveBlocks& directive,
                const std::vector<std::string>& values,
                const Token& token
            );
            void parseErrorPage(
                ADirectiveBlocks& directive,
                const std::vector<std::string>& values,
                const Token& token
            );
			void parseAutoIndex(
                ADirectiveBlocks& directive,
                const std::vector<std::string>& values,
				const Token& token
            );

            // ===== Directive handlers for Location =====

            void parseCgi(
                Location& loc,
                const std::vector<std::string>& values,
                const std::string& key,
				const Token& token
            );
            void parseAcceptedMethods(
                Location& loc,
                const std::vector<std::string>& values,
				const Token &token
            );
            void parseUploadEnable(
                Location& loc,
                const std::vector<std::string>& values,
				const Token& token
            );
            void parseUploadPath(
                Location& loc,
                const std::vector<std::string>& values,
				const Token& token
            );
            void parseRedirect(
                Location& loc,
                const std::vector<std::string>& values,
				const Token& token
            );

            // ===== Utils of parseRedirct =====

            void parseReturnTwoArgs(
                cfg::Location& loc,
                const std::string& codeStr,
                const std::string& param,
                const Token& token
            );

            void parseReturnSingleArg(
                cfg::Location& loc,
                const std::string& value,
                const Token& token
            );

            // ===== Helpers =====

            const Token& current() const;
            const Token& peek(size_t offset) const;
            bool is(TokenType type) const;
            void consume(TokenType type, const std::string& what);
            void consumeSemicolon(const std::string& directive);
            void skipTrivials();

        private:
            /**
            * @brief Convert raw parsed values into ConfigValue objects with source location.
            *
            *
            * @tparam T The underlying value type (e.g. std::string, int, bool).
            * @param values (const std::vector<T>&): Parsed directive values.
            * @param token (const Token&): Token used to extract source location information.
            *
            * @return std::vector<ConfigValue<T>> A vector of ConfigValue objects
            *         corresponding to the given values.
            */
            template <typename T>
            std::vector<ConfigValue<T> > makeConfigValues(
                const std::vector<T>& values,
                const Token& token
            ) const
            {
                std::vector<ConfigValue<T> > result;

                result.reserve(values.size());

                for (typename std::vector<T>::const_iterator it = values.begin();
                    it != values.end();
                    ++it)
                {
                    result.push_back(
                        ConfigValue<T>(*it, token, file_)
                    );
                }

                return (result);
            }
    };
}

#endif
