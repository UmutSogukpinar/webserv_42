// ===== Built-in includes =====
#include <sys/epoll.h>

// ===== Custom includes =====
#include "cgi/CGIHandler.hpp"
#include "constants/CgiConstants.hpp"
#include "server/context/cgi/CgiContext.hpp"
#include "server/context/client/ClientContext.hpp"
#include "utils.hpp"

/**
 * @brief Constructs an epoll context for one CGI pipe endpoint.
 *
 * @param fd Pipe file descriptor monitored by this context.
 * @param client Client context that owns the CGI request.
 * @param type Whether this context handles CGI input or output.
 */
CgiContext::CgiContext(
    int fd,
    ClientContext *client,
    CgiContextType type)
    : ASocketContext(fd, NULL, EPOLL_MODE_ONE_SHOT),
      client_(client),
      type_(type)
{}

/**
 * @brief Unregisters this CGI context from its client on destruction.
 */
CgiContext::~CgiContext()
{
    if (client_)
        client_->unregisterCgiContext(this, type_);
}

/**
 * @brief Handles an epoll event for the CGI pipe endpoint.
 *
 * @param events epoll event mask delivered for this pipe.
 */
void CgiContext::handleEvent(uint32_t events)
{
    bool finished = false;
    touch();

    if (!client_)
    {
        markForDeletion();
        return;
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
    else if (client_->hasImmediateCgiWork())
        requestQueueRetry();
}

/**
 * @brief Handles timeout checks for a CGI pipe context.
 *
 * @param now Current timestamp used for timeout comparison.
 */
void CgiContext::handleTimeout(std::time_t now)
{
    if (!client_)
    {
        markForDeletion();
        return;
    }

    if (now - getLastActivity() < cgi::TIMEOUT_SECONDS)
        return;

    if (client_->handleCgiTimeout(type_))
        markForDeletion();
}

/**
 * @brief Detaches the owning client without notifying it.
 */
void CgiContext::detachClient()
{
    client_ = NULL;
}
