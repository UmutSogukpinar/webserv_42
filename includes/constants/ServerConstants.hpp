#ifndef SERVER_CONSTANTS_HPP
# define SERVER_CONSTANTS_HPP

# include <cstddef>
# include <ctime>

namespace server_limits
{
    static const int MAX_EPOLL_EVENTS = 1024;
    static const int EPOLL_WAIT_TIMEOUT_MS = 500;
    static const int QUEUE_TIMESLICE_MS = 500;

    static const int MAX_ACCEPTS_PER_EVENT = 16;
    static const int MAX_READS_PER_EVENT = 16;
    static const int MAX_WRITES_PER_EVENT = 16;
    static const size_t FILE_SEND_CHUNK_SIZE = 64 * 1024;

    static const std::time_t CLIENT_IDLE_TIMEOUT_SECONDS = 30;
    static const std::time_t HEADER_TIMEOUT_SECONDS = 10;
    static const std::time_t BODY_TIMEOUT_SECONDS = 30;
    static const std::time_t WRITE_TIMEOUT_SECONDS = 30;
}

#endif
