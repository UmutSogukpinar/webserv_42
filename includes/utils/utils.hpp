#ifndef UTILS_HPP
# define UTILS_HPP

// ============= Includes ==============

#include <sstream>
#include <string>  

// ============== Color codes for terminal output ==============

# ifndef RED
#  define RED     "\033[0;31m"
# endif

# ifndef GREEN
#  define GREEN   "\033[0;32m"
# endif

# ifndef BLUE
#  define BLUE    "\033[1;34m"
# endif

# ifndef YELLOW
#  define YELLOW  "\033[1;33m"
# endif

# ifndef RESET
#  define RESET   "\033[0m"
# endif

// ============== Log level definitions ==============

# ifndef INFO
#  define INFO    "[INFO]"
# endif

# ifndef ERROR
#  define ERROR   "[ERROR]"
# endif

# ifndef WARNING
#  define WARNING "[WARNING]"
# endif

# ifndef DEBUG
#  define DEBUG   "[DEBUG]"
# endif

# ifndef RUNNING
#  define RUNNING "[RUNNING]"
# endif

# ifndef SHUTDOWN
#  define SHUTDOWN "[SHUTDOWN]"
# endif

// ============== Miscellaneous ==============

# ifndef SPACE
#  define SPACE   " "
# endif

// ============== HTTP Status Codes ==============

# define HTTP_OK 200
# define HTTP_CREATED 201
# define HTTP_NO_CONTENT 204
# define HTTP_MOVED_PERMANENTLY 301
# define HTTP_FOUND 302
# define HTTP_NOT_MODIFIED 304
# define HTTP_BAD_REQUEST 400
# define HTTP_UNAUTHORIZED 401
# define HTTP_FORBIDDEN 403
# define HTTP_NOT_FOUND 404

// ============== Buffer Size ==============

# ifndef BUFFER_SIZE
#  define BUFFER_SIZE 8192
# endif

// ============== Functions ==============

template <typename T>
std::string toStr(const T& value)
{
    std::ostringstream oss;
    oss << value;
    return (oss.str());
}

inline std::string boolToStr(bool value)
{
    return (value ? "true" : "false");
}

std::string quote(const std::string& text);
std::string trim(const std::string& str);
int ft_stoi(const std::string& input);


#endif
