#include "../../includes/CGIHandler.hpp"
#include "../../includes/http/Request.hpp"
#include "../../includes/config/directives/Location.hpp"

// ========== Constructors & Destructor ==========

CGIHandler::CGIHandler()
    : request_(NULL), location_(NULL) {}

CGIHandler::CGIHandler(
    const http::Request* request,
    const cfg::Location* location
)
    : request_(request),
      location_(location)
{
    parseLocationAndRequest();
}

CGIHandler::~CGIHandler() {}

void CGIHandler::run()
{

}

void CGIHandler::parseLocationAndRequest()
{
    if (!request_ || !location_)  return ;

    root_ = location_->getRoot().getValue();
    cookies_ = request_->getRawCookies();
    cgiPass_ = location_->getCgiPass().getValue();
    queryString_ = request_->getQueryString();

    parsePathInfo();
}

bool CGIHandler::parsePathInfo()
{
    const std::string &requestPath = request_->getPath();
    std::size_t endPos;
    std::size_t extensionStartPos;

    if (requestPath.empty()) return (false);
    if (!findScriptEnd(endPos, extensionStartPos)) return (false);

    scriptName_ = requestPath.substr(0, endPos);

    if (endPos > extensionStartPos)
        scriptExtension_ = requestPath.substr(
            extensionStartPos,
            endPos - extensionStartPos
        );

    if (endPos < requestPath.length())
        pathInfo_ = requestPath.substr(endPos);

    return (true);
}

bool CGIHandler::findScriptEnd(
    std::size_t &endPos,
    std::size_t &extensionStartPos
)
{
    const std::vector<ConfigValue<std::string> > &extensions =
        location_->getCgiExtensions();
    const std::string &requestPath = request_->getPath();
    static const char SLASH = '/';

    std::vector<ConfigValue<std::string> >::const_iterator extensionIt =
        extensions.begin();

    for (; extensionIt != extensions.end(); ++extensionIt)
    {
        const std::string &extension = extensionIt->getValue();

        if (extension.empty())
            continue;

        std::size_t pos = requestPath.find(extension);
        while (pos != std::string::npos)
        {
            std::size_t nextPos = pos + extension.length();

            if (nextPos == requestPath.length()
                || requestPath[nextPos] == SLASH)
            {
                extensionStartPos = pos;
                endPos = nextPos;
                return (true);
            }
            pos = requestPath.find(extension, pos + 1);
        }
    }
    return (false);
}
