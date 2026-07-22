#ifndef PARSER_HPP
# define PARSER_HPP

// ===== Built-in includes =====
# include <map>

// ===== Custom includes =====
# include "Token.hpp"
# include "../Config.hpp"

class Tokenizer;

namespace directive
{
    // ===== Server directives =====

    static const char SERVER[]               = "server";
    static const char LISTEN[]               = "listen";
    static const char SERVER_NAME[]          = "server_name";
    static const char ROOT[]                 = "root";
    static const char INDEX[]                = "index";
    static const char CLIENT_MAX_BODY_SIZE[] = "client_max_body_size";
    static const char ERROR_PAGE[]           = "error_page";
    static const char LOCATION[]             = "location";

    // ===== Location directives =====

    static const char CGI_PASS[]        = "cgi_pass";
    static const char CGI_EXT[]         = "cgi_ext";
    static const char UPLOAD_PATH[]     = "upload_path";
    static const char ALLOWED_METHODS[] = "allowed_methods";
    static const char AUTOINDEX[]       = "autoindex";
    static const char UPLOAD_ENABLE[]   = "upload_enable";
    static const char RETURN[]          = "return";
}

namespace symbol
{
    static const char LBRACE[] = "{";
    static const char RBRACE[] = "}";
}

namespace cfg
{
    class Parser
    {
        private:

            typedef void (Parser::*ServerDirectiveHandler)(
                Server&,
                const std::vector<std::string>&,
                const Token&
            );
            typedef std::map<
                std::string,
                ServerDirectiveHandler
            > ServerDirectiveHandlerMap;
            typedef void (Parser::*LocationDirectiveHandler)(
                Location&,
                const std::vector<std::string>&,
                const Token&
            );
            typedef std::map<
                std::string,
                LocationDirectiveHandler
            > LocationDirectiveHandlerMap;

            // ===== Attributes =====

            cfg::Config&                  config_;
            const Tokenizer&              tokenizer_;
            const std::vector<Token>*     toks_;
            size_t                        pos_;
            std::string                   file_;
            ServerDirectiveHandlerMap     handlerMap_;
            LocationDirectiveHandlerMap   locationHandlerMap_;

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
            void initServerDirectiveHandlers();
            void initLocationDirectiveHandlers();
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

            void parseServerRoot(
                Server& server,
                const std::vector<std::string>& values,
                const Token& token
            );
            void parseServerIndexes(
                Server& server,
                const std::vector<std::string>& values,
                const Token& token
            );
            void parseServerErrorPage(
                Server& server,
                const std::vector<std::string>& values,
                const Token& token
            );
            void parseServerAutoIndex(
                Server& server,
                const std::vector<std::string>& values,
                const Token& token
            );
            void parseServerLocation(
                Server& server,
                const std::vector<std::string>& values,
                const Token& token
            );

            void dispatchLocationDirective(
                const std::string & key,
                Location & location,
                const std::vector<std::string> & values,
                const Token & token
            );

            void parseLocationRoot(
                Location& location,
                const std::vector<std::string>& values,
                const Token& token
            );
            void parseLocationIndexes(
                Location& location,
                const std::vector<std::string>& values,
                const Token& token
            );
            void parseLocationErrorPage(
                Location& location,
                const std::vector<std::string>& values,
                const Token& token
            );
            void parseLocationAutoIndex(
                Location& location,
                const std::vector<std::string>& values,
                const Token& token
            );
            void parseLocationCgiPass(
                Location& location,
                const std::vector<std::string>& values,
                const Token& token
            );
            void parseLocationCgiExt(
                Location& location,
                const std::vector<std::string>& values,
                const Token& token
            );

            void parseListen(
                Server& srv,
                const std::vector<std::string>& values,
                const Token& token
            );
            void parseServerName(
                Server& srv,
                const std::vector<std::string>& values,
                const Token& token
            );
			void parseCMBS(
                Server& srv,
                const std::vector<std::string>& values,
                const Token& token
            );
            void parseIndexes(
                ACommonDirectives& directive,
                const std::vector<std::string>& values,
                const Token& token
            
            );
            void parseRoot(
                ACommonDirectives& directive,
                const std::vector<std::string>& values,
                const Token& token
            );
            void parseErrorPage(
                ACommonDirectives& directive,
                const std::vector<std::string>& values,
                const Token& token
            );
			void parseAutoIndex(
                ACommonDirectives& directive,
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

            // ===== Utils of parseRedirect() =====

            void parseReturnTwoArgs(
                Location& loc,
                const std::string& codeStr,
                const std::string& param,
                const Token& token
            );

            void parseReturnSingleArg(
                Location& loc,
                const std::string& value,
                const Token& token
            );

            // ===== Utils of parseCgi() =====

            void validateSingleDirectiveValue(
                const std::vector<std::string>& values,
                const std::string& key,
                const Token& token
            ) const;


            void parseCgiPass(
                Location& loc,
                const std::vector<std::string>& values,
                const Token& token
            );

            void parseCgiScript(
                Location& loc,
                const std::string& value,
                const Token& token
            );

            void parseCgiExtensions(
                Location& loc,
                const std::vector<std::string>& values,
                const Token& token
            );

            // ===== Utils of parseAutoIndex() =====

            bool parseOnOff(const std::string& val, const Token& token);


            // ===== Utils of parseListen() =====
            
            void extractListenArgs(
                const std::vector<std::string>& values,
                const Token& token,
                std::string& address,
                bool& isDefault
            );

            void splitListenAddress(
                const std::string& address,
                const Token& token,
                std::string& ip,
                std::string& portStr
            );

            uint16_t parseListenPort(
                const std::string& portStr,
                const Token& token
            );

            void addListenDirective(
                Server& srv,
                const Token& token,
                const std::string& ip,
                uint16_t port,
                bool isDefault
            );

            // ===== Helpers =====

            const Token& current() const;
            bool isType(TokenType type) const;
            bool isValue(const std::string& val) const;
            bool isLine(size_t line) const;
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
