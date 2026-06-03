#include <vector>
#include <dirent.h>
#include <algorithm>

#include "../../includes/server/context/Connection.hpp"

/**
 * @brief Builds an autoindex HTML response for a directory.
 *
 * Generates a directory listing and sends it as text/html. For HEAD requests,
 * only the headers are sent while preserving the correct Content-Length.
 *
 * @param fullPath Resolved filesystem path of the directory.
 * @param requestPath Original request path used for generated links.
 * @param isHead True when handling HEAD, false when handling GET.
 */
void Connection::buildAutoIndexResponse(
    const std::string& fullPath,
    const std::string& requestPath,
    bool isHead
)
{
    const std::string listing = buildAutoIndex(fullPath, requestPath);

    response_.reset();
    response_.setStatus(HTTP_OK);
    response_.setHeader("Content-Type", "text/html");

    if (isHead)
    {
        response_.setBody("");
        response_.setHeader("Content-Length", toStr(listing.size()));
    }
    else
    {
        response_.setBody(listing);
    }

    finalizeResponse();
}

std::string Connection::buildAutoIndex(const std::string& dirPath, const std::string& uriPath) const
{
    DIR* dir = opendir(dirPath.c_str());
    if (!dir) return ("");

    std::vector<std::string> entries;
    struct dirent* entry = NULL;
    while ((entry = readdir(dir)) != NULL)
    {
        const std::string name = entry->d_name;
        if (name == "." || name == "..") continue;
        entries.push_back(name);
    }
    closedir(dir);

    std::sort(entries.begin(), entries.end());

    std::ostringstream html;
    std::string base = uriPath;
    if (base.empty()) base = "/";
    if (base[base.length() - 1] != '/') base += "/";

    html << "<html><head><title>Index of " << base
         << "</title></head><body>";
    html << "<h1>Index of " << base << "</h1><hr><pre>";

    for (size_t i = 0; i < entries.size(); ++i)
    {
        const std::string& name = entries[i];
        const std::string full = joinPath(dirPath, name);
        const bool isDir = isDirectory(full);
        const std::string display = isDir ? name + "/" : name;

        html << "<a href=\"" << base << display << "\">"
             << display << "</a>\n";
    }

    html << "</pre><hr></body></html>";
    return (html.str());
}
