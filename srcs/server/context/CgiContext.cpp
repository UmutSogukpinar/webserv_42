// ===== Built-in includes =====
#include <sys/epoll.h>

// ===== Custom includes =====
#include "server/context/ASocketContext.hpp"
#include "utils.hpp"

CgiContext::CgiContext(
    int fd,
    ClientContext* client,
    CgiContextType type
) : ASocketContext(fd, NULL), client_(client), type_(type) {}

CgiContext::~CgiContext() {}

void CgiContext::handleEvent(uint32_t events)
{
    bool finished = false;

    switch (type_)
    {
    case CGI_INPUT_CONTEXT:
        finished = client_->handleCgiInputEvent(events);
        break;

    case CGI_OUTPUT_CONTEXT:
        finished = client_->handleCgiOutputEvent(events);
        break;

    default:
        break;
    }

    if (finished)
    {
        setFd(fd::INVALID_FD);
        markForDeletion();
    }
}
