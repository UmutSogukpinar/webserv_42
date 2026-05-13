#include <string>
#include <unistd.h>
#include <sys/stat.h>

#include "../../includes/utils/utils.hpp"

bool isDirectory(const std::string& path)
{
    struct stat st;
    if (stat(path.c_str(), &st) != status::SUCCESS) return (false);
    return (S_ISDIR(st.st_mode));
}

bool isRegularFile(const std::string& path)
{
    struct stat st;
    if (stat(path.c_str(), &st) != status::SUCCESS) return (false);
    return (S_ISREG(st.st_mode));
}

bool isDirectoryMode(mode_t mode)
{
    return (S_ISDIR(mode));
}

bool isRegularFileMode(mode_t mode)
{
    return (S_ISREG(mode));
}

bool isExecutablePath(const std::string& path)
{
    return (access(path.c_str(), X_OK) == status::SUCCESS);
}

bool isWritablePath(const std::string& path)
{
    return (access(path.c_str(), W_OK) == status::SUCCESS);
}

bool isReadablePath(const std::string& path)
{
    return (access(path.c_str(), R_OK) == status::SUCCESS);
}
