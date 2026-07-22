#include <string>
#include <unistd.h>
#include <sys/stat.h>

#include "../../includes/utils/utils.hpp"

/**
 * @brief Retrieves filesystem metadata for a given path.
 *
 * @param path Filesystem path to inspect.
 * @param outStat Reference to the stat structure that receives metadata.
 *
 * @return True if stat() succeeds, false otherwise.
 */
bool getPathStat(const std::string& path, struct stat& outStat)
{
    return (stat(path.c_str(), &outStat) == status::SUCCESS);
}

/**
 * @brief Checks whether a path points to a directory.
 *
 * @param path Filesystem path to check.
 *
 * @return True if the path is a directory, false otherwise.
 */
bool isDirectory(const std::string& path)
{
    struct stat st;
    if (stat(path.c_str(), &st) != status::SUCCESS) return (false);
    return (S_ISDIR(st.st_mode));
}

/**
 * @brief Checks whether a path points to a regular file.
 *
 * @param path Filesystem path to check.
 *
 * @return True if the path is a regular file, false otherwise.
 */
bool isRegularFile(const std::string& path)
{
    struct stat st;
    if (stat(path.c_str(), &st) != status::SUCCESS) return (false);
    return (S_ISREG(st.st_mode));
}

/**
 * @brief Checks whether a file mode represents a directory.
 *
 * @param mode File mode value obtained from a stat structure.
 *
 * @return True if the mode belongs to a directory, false otherwise.
 */
bool isDirectoryMode(mode_t mode)
{
    return (S_ISDIR(mode));
}

/**
 * @brief Checks whether a file mode represents a regular file.
 *
 * @param mode File mode value obtained from a stat structure.
 *
 * @return True if the mode belongs to a regular file, false otherwise.
 */
bool isRegularFileMode(mode_t mode)
{
    return (S_ISREG(mode));
}

/**
 * @brief Checks whether a path is executable.
 *
 * @param path Filesystem path to check.
 *
 * @return True if the path is executable, false otherwise.
 */
bool isExecutablePath(const std::string& path)
{
    return (access(path.c_str(), X_OK) == status::SUCCESS);
}

/**
 * @brief Checks whether a path is writable.
 *
 * @param path Filesystem path to check.
 *
 * @return True if the path is writable, false otherwise.
 */
bool isWritablePath(const std::string& path)
{
    return (access(path.c_str(), W_OK) == status::SUCCESS);
}

/**
 * @brief Checks whether a path is readable.
 *
 * @param path Filesystem path to check.
 *
 * @return True if the path is readable, false otherwise.
 */
bool isReadablePath(const std::string& path)
{
    return (access(path.c_str(), R_OK) == status::SUCCESS);
}