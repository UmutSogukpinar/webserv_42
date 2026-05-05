#include "../../includes/server/context/Connection.hpp"
#include "../../includes/cgi/CGIHandler.hpp"

/**
 * @brief Processes the resolved HTTP request.
 *
 * If the connection already has an error status, request processing is skipped
 * so an error response can be generated instead.
 *
 * CGI requests are delegated to the CGI handler. Non-CGI requests continue
 * through the static request processing path.
 */
void Connection::processRequest()
{
    static const int SUCCESS_STATUS_THRESHOLD = 300;
    if (status_ >= SUCCESS_STATUS_THRESHOLD)
    {
        // TODO: buildErrorResponse();
        return ;
    }

    if (isCgiRequest())
    {
        processCgi();
        return ;
    }

    processStaticRequest();
}

// ====================== Utils of process() ======================

/**
 * @brief Executes the current request through the CGI handler.
 *
 * Prepares the CGI handler with the current request and location, starts
 * CGI execution, and moves the connection to the writing state.
 */
void Connection::processCgi()
{
    cgi_.arrangeForNextRequest(&request_, location_);
    cgi_.run();

    state_ = WRITING;
}

/**
 * @brief Processes a non-CGI request.
 *
 * This function handles the static request path and moves the connection
 * to the writing state once processing is ready to produce a response.
 */
void Connection::processStaticRequest()
{
    state_ = WRITING;
}

// ================ Getter & Setter ================
