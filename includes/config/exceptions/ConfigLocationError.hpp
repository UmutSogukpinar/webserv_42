#ifndef CONFIG_LOCATION_ERROR_HPP
# define CONFIG_LOCATION_ERROR_HPP

// ===== Built-in includes =====
# include <exception>

// ===== Custom includes =====
# include "SourceLocation.hpp"

class ConfigLocationError : public std::exception
{
    private:
        std::string     message_;
        SourceLocation  srcLoc_;
        mutable std::string full_;
        bool isThereSrcLoc_;

    public:
        ConfigLocationError(const std::string& message);
        ConfigLocationError(
            const std::string& message,
            const SourceLocation& loc
        );

        ConfigLocationError(const ConfigLocationError& other);
        ConfigLocationError& operator=(const ConfigLocationError& other);
        virtual ~ConfigLocationError() throw();

        virtual const char* what() const throw();

};

#endif
