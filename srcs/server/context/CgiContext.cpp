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

CgiContext::~CgiContext()
{
    if (client_)
        client_->unregisterCgiContext(this, type_);
}

void CgiContext::handleEvent(uint32_t events)
{
    bool finished = false;
    touch();

    if (!client_)
    {
        markForDeletion();
        return ;
    }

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
        markForDeletion();
}

void CgiContext::handleTimeout(std::time_t now)
{
    static const std::time_t CGI_CONTEXT_TIMEOUT_SECONDS = 10;

    if (!client_)
    {
        markForDeletion();
        return ;
    }

    if (now - getLastActivity() < CGI_CONTEXT_TIMEOUT_SECONDS) return ;

    if (client_->handleCgiTimeout(type_))
        markForDeletion();
}

void CgiContext::detachClient()
{
    client_ = NULL;
}
