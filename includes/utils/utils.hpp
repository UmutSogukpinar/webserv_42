#ifndef UTILS_HPP
# define UTILS_HPP

// ======= Built-in includes =======
#include <sstream>
#include <string>
#include <fstream>
#include <stdint.h>
#include <sys/types.h>
#include <sys/epoll.h>

// ======= Typedefs =======

typedef uint16_t http_status;

// ======= Global log stream =======

extern std::ofstream g_accessLog;
static const char ACCESS_LOG_PATH[] = "access.log";

namespace SizeUnit
{
    static const size_t KB = 1024;
    static const size_t MB = KB * 1024;
    static const size_t GB = MB * 1024;
}

// ======= Server & epoll constants =======

namespace fd
{
    const int INVALID_EPFD = -1;
    const int INVALID_FD = -1;
}

// ======== Pipe Constants ========

namespace pipe_io
{
    const int READ_END = 0;
    const int WRITE_END = 1;
}

namespace status
{
    const int FAILURE = -1;
    const int SUCCESS = 0;
}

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

enum HttpStatus
{
    HTTP_CONTINUE = 100,

    HTTP_OK = 200,
    HTTP_CREATED = 201,
    HTTP_NO_CONTENT = 204,

    HTTP_MOVED_PERMANENTLY = 301,
    HTTP_FOUND = 302,
    HTTP_SEE_OTHER = 303,
    HTTP_NOT_MODIFIED = 304,
    HTTP_TEMPORARY_REDIRECT = 307,
    HTTP_PERMANENT_REDIRECT = 308,

    HTTP_BAD_REQUEST = 400,
    HTTP_UNAUTHORIZED = 401,
    HTTP_FORBIDDEN = 403,
    HTTP_NOT_FOUND = 404,
    HTTP_METHOD_NOT_ALLOWED = 405,
    HTTP_REQUEST_TIMEOUT = 408,
    HTTP_CONFLICT = 409,
    HTTP_LENGTH_REQUIRED = 411,
    HTTP_PAYLOAD_TOO_LARGE = 413,
    HTTP_URI_TOO_LONG = 414,
    HTTP_UNSUPPORTED_MEDIA_TYPE = 415,
    HTTP_HEADERS_TOO_LARGE = 431,

    HTTP_INTERNAL_SERVER_ERROR = 500,
    HTTP_NOT_IMPLEMENTED = 501,
    HTTP_BAD_GATEWAY = 502,

    HTTP_SERVICE_UNAVAILABLE = 503,
    HTTP_GATEWAY_TIMEOUT = 504,

    HTTP_VERSION_NOT_SUPPORTED = 505
};

// ================ HTTP Methods ================

# ifndef METHOD_GET
#  define METHOD_GET     "GET"
# endif

# ifndef METHOD_POST
#  define METHOD_POST    "POST"
# endif

# ifndef METHOD_DELETE
#  define METHOD_DELETE  "DELETE"
# endif

# ifndef METHOD_PUT
#  define METHOD_PUT     "PUT"
# endif

# ifndef METHOD_HEAD
#  define METHOD_HEAD    "HEAD"
# endif

# ifndef METHOD_OPTIONS
#  define METHOD_OPTIONS "OPTIONS"
# endif

// ============== Buffer Size ==============

# ifndef BUFFER_SIZE
#  define BUFFER_SIZE 4096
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

std::string joinPath(
    const std::string &left,
    const std::string &right
);

std::string trim(const std::string& str);
std::string toLower(std::string str);
int ft_stoi(const std::string& input);

void freeArgv(char **argv);

struct epoll_event makeEpollEvent(uint32_t events, void* ptr);

// ======== File utils ========

bool isRegularFile(const std::string& path);
bool isDirectory(const std::string& path);
bool isDirectoryMode(mode_t mode);
bool isRegularFileMode(mode_t mode);
bool isWritablePath(const std::string& path);
bool isExecutablePath(const std::string& path);
bool isReadablePath(const std::string& path);
bool getPathStat(const std::string& path, struct stat& outStat);

#endif
