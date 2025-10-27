#ifndef UTILS_HPP
# define UTILS_HPP

// ============= Includes ==============
#include <sstream>
#include <string>  

// ============== Color codes for terminal output ==============

# define RED     "\033[0;31m"
# define GREEN   "\033[0;32m"
# define BLUE    "\033[1;34m"
# define YELLOW  "\033[1;33m"
# define RESET   "\033[0m"

// ============== Log level definitions ==============

# define INFO    "[INFO]"
# define ERROR   "[ERROR]"
# define WARNING "[WARNING]"
# define DEBUG   "[DEBUG]"
# define RUNNING "[RUNNING]"
# define SHUTDOWN "[SHUTDOWN]"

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

# define BUFFER_SIZE 8192

// ============== Functions ==============

int ft_stoi(const std::string& input);

template <typename T>
std::string toStr(const T& value)
{
    std::ostringstream oss;
    oss << value;
    return (oss.str());
}

std::string quote(const std::string& text);
void errorSimple(const std::string& msg);


#endif
