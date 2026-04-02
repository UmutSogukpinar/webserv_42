#include "../../../includes/server/context/Connection.hpp"
#include "../../../includes/CGIHandler.hpp"

void Connection::processRequest()
{
    static const int SUCCESS_STATUS_THRESHOLD = 300;
    if (status_ > SUCCESS_STATUS_THRESHOLD)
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

void Connection::processCgi()
{
    CGIHandler cgi(request_, location_);

    cgi.run();

    state_ = WRITING;
}
void Connection::processStaticRequest()
{

}

// ================ Getter & Setter ================

