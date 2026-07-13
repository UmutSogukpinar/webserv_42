#ifndef CGI_CONSTANTS_HPP
# define CGI_CONSTANTS_HPP

# include <cstddef>

namespace cgi
{
    static const int TIMEOUT_SECONDS = 10;
    static const int MAX_READS_PER_EVENT = 16;
    static const std::size_t MAX_OUTPUT_SIZE = 10 * 1024 * 1024;
}

#endif
