#ifndef CONFIG_SERVER_ERROR_HPP
# define CONFIG_SERVER_ERROR_HPP

// ===== Standard includes =====
# include <exception>

// ===== Custom includes =====
# include "../SourceLocation.hpp"

class configServerError : public std::exception
{

    private:
        std::string     message_;
        SourceLocation  srcLoc_;
        mutable std::string full_;
        bool isThereSrcLoc_;

    public:
        configServerError(const std::string& message);
        configServerError(
            const std::string& message,
            const SourceLocation& loc
        );

        configServerError(const configServerError& other);
        configServerError& operator=(const configServerError& other);
        virtual ~configServerError() throw();

        virtual const char* what() const throw();

};

#endif
