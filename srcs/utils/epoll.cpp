#include <cstring>
#include <sys/epoll.h>

#include "../../includes/utils/utils.hpp"

struct epoll_event makeEpollEvent(uint32_t events, void* ptr)
{
    struct epoll_event ev;

    std::memset(&ev, 0, sizeof(ev));
    ev.events = events | EPOLLET;
    ev.data.ptr = ptr;
    return (ev);
}
