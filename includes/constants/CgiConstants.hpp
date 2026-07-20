#ifndef CGI_CONSTANTS_HPP
# define CGI_CONSTANTS_HPP

# include <cstddef>

namespace cgi
{
    static const int TIMEOUT_SECONDS = 10;
    static const int MAX_READS_PER_EVENT = 16;
    static const std::size_t MAX_WRITE_SIZE = 64 * 1024;
    static const std::size_t MAX_OUTPUT_SIZE = 10 * 1024 * 1024;

    namespace extension
    {
        static const char PYTHON[] = ".py";
        static const char PHP[] = ".php";
        static const char JAVASCRIPT[] = ".js";
    }

    namespace executable
    {
        static const char PYTHON[] = "/usr/bin/python3";
        static const char PHP[] = "/usr/bin/php-cgi";
        static const char JAVASCRIPT[] = "/usr/bin/node";
    }
}

#endif
