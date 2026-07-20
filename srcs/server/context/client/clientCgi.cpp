// ===== Built-in includes =====
#include <sys/epoll.h>
#include <unistd.h>
#include <cerrno>

// ===== Custom includes =====
#include "utils.hpp"
#include "cgi/CGIError.hpp"
#include "server/Server.hpp"
#include "server/exceptions/ServerError.hpp"
#include "server/context/client/ClientContext.hpp"

/**
 * @brief Registers CGI pipe contexts in epoll for the active request.
 *
 * Creates input and output CgiContext objects for valid CGI pipe descriptors
 * and arms them with the appropriate epoll events.
 */
void ClientContext::registerCgiContexts()
{
    if (cgiRegistered_) return ;

    int inputFd = conn_.getCgiInputFd();
    if (inputFd >= 0)
    {
        CgiContext* inputCtx = new CgiContext(inputFd, this, CGI_INPUT_CONTEXT);
        try
        {
            inputCtx->updateEvents(EPOLLOUT | EPOLLRDHUP);
        }
        catch (const core::ServerError&)
        {
            delete inputCtx;
            throw core::ServerError(
                "epoll_ctl(CGI input)",
                "",
                core::FATAL_HTTP_SERVER_ERROR,
                errno
            );
        }
        cgiInputCtx_ = inputCtx;
    }

    int outputFd = conn_.getCgiOutputFd();
    if (outputFd >= 0)
    {
        CgiContext* outputCtx =
            new CgiContext(outputFd, this, CGI_OUTPUT_CONTEXT);
        try
        {
            outputCtx->updateEvents(EPOLLIN | EPOLLRDHUP);
        }
        catch (const core::ServerError&)
        {
            delete outputCtx;
            throw core::ServerError(
                "epoll_ctl(CGI output)",
                "",
                core::FATAL_HTTP_SERVER_ERROR,
                errno
            );
        }
        cgiOutputCtx_ = outputCtx;
    }

    cgiRegistered_ = true;
}

/**
 * @brief Destroys both CGI pipe contexts owned by this client.
 */
void ClientContext::cleanupCgiContexts()
{
    cleanupCgiContext(cgiInputCtx_);
    cleanupCgiContext(cgiOutputCtx_);
    cgiRegistered_ = false;
}

/**
 * @brief Removes one CGI context from epoll and deletes it.
 *
 * @param ctx CGI context pointer reference to clean and null out.
 */
void ClientContext::cleanupCgiContext(CgiContext*& ctx)
{
    if (!ctx) return ;

    const int epfd = ASocketContext::getEpollFd();
    const int cgiFd = ctx->getFd();

    if (cgiFd >= 0)
    {
        epoll_ctl(epfd, EPOLL_CTL_DEL, cgiFd, NULL);
        close(cgiFd);
    }

    ctx->detachClient();
    delete ctx;
    ctx = NULL;
}

/**
 * @brief Handles epoll events for the CGI input pipe.
 *
 * @param events epoll event mask for the CGI stdin pipe.
 *
 * @return true when the CGI input context can be deleted.
 */
bool ClientContext::handleCgiInputEvent(uint32_t events)
{
    try
    {
        if (events & (EPOLLERR | EPOLLHUP | EPOLLRDHUP))
        {
            conn_.closeCgiInput();
            return (true);
        }

        if (!(events & EPOLLOUT)) return (false);

        return (conn_.handleCgiInput());
    }
    catch (const CGIError& e)
    {
        conn_.failCgi(static_cast<http_status>(e.getStatusCode()));
    }
    catch (const std::exception&)
    {
        conn_.failCgi(HTTP_INTERNAL_SERVER_ERROR);
    }

    updateEvents(EPOLLIN | EPOLLOUT | EPOLLRDHUP);
    return (true);
}

/**
 * @brief Handles epoll events for the CGI output pipe.
 *
 * @param events epoll event mask for the CGI stdout pipe.
 *
 * @return true when the CGI output context can be deleted.
 */
bool ClientContext::handleCgiOutputEvent(uint32_t events)
{
    try
    {
        if (events & EPOLLERR)
        {
            conn_.closeCgiOutput();
            conn_.failCgi(HTTP_BAD_GATEWAY);
            cgiRegistered_ = false;
            updateEvents(EPOLLIN | EPOLLOUT | EPOLLRDHUP);
            return (true);
        }

        if (events & (EPOLLIN | EPOLLHUP | EPOLLRDHUP | EPOLLERR))
            conn_.handleCgiOutput();

        if (conn_.finalizeCgiIfReady())
        {
            conn_.closeCgiOutput();
            cgiRegistered_ = false;
            updateWriteTimer();
            updateEvents(EPOLLIN | EPOLLOUT | EPOLLRDHUP);
            return (true);
        }
    }
    catch (const CGIError& e)
    {
        conn_.failCgi(static_cast<http_status>(e.getStatusCode()));
        cgiRegistered_ = false;
        updateWriteTimer();
        updateEvents(EPOLLIN | EPOLLOUT | EPOLLRDHUP);
        return (true);
    }
    catch (const std::exception&)
    {
        conn_.failCgi(HTTP_INTERNAL_SERVER_ERROR);
        cgiRegistered_ = false;
        updateWriteTimer();
        updateEvents(EPOLLIN | EPOLLOUT | EPOLLRDHUP);
        return (true);
    }

    return (false);
}

/**
 * @brief Checks whether the active CGI pipe can continue immediately.
 *
 * @return true when CGI I/O stopped only because its work quota ended.
 */
bool ClientContext::hasImmediateCgiWork() const
{
    return (conn_.hasImmediateCgiWork());
}

/**
 * @brief Handles timeout notification from a CGI pipe context.
 *
 * @return true when the notifying CGI context can be deleted.
 */
bool ClientContext::handleCgiTimeout(CgiContextType)
{
    if (!conn_.isCgiRunning()) return (true);

    if (!conn_.checkCgiTimeout()) return (false);

    cgiRegistered_ = false;
    updateWriteTimer();
    updateEvents(EPOLLIN | EPOLLOUT | EPOLLRDHUP);
    return (true);
}

/**
 * @brief Clears the matching CGI context pointer after context destruction.
 *
 * @param ctx CGI context being unregistered.
 * @param type Input or output context type.
 */
void ClientContext::unregisterCgiContext(CgiContext* ctx, CgiContextType type)
{
    if (type == CGI_INPUT_CONTEXT && cgiInputCtx_ == ctx)
        cgiInputCtx_ = NULL;
    else if (type == CGI_OUTPUT_CONTEXT && cgiOutputCtx_ == ctx)
        cgiOutputCtx_ = NULL;

    if (!cgiInputCtx_ && !cgiOutputCtx_)
        cgiRegistered_ = false;
}
