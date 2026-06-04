#include <string>

#include "../../includes/utils/utils.hpp"

/**
 * @brief Wraps a string in double quotes.
 *
 * @param text (std::string): The input string to quote.
 *
 * @return (std::string): A new string enclosed in double quotes.
 */
std::string quote(const std::string& text)
{
    return ("\"" + text + "\"");
}

/**
 * @brief Joins two paths together.

 * @param left The left part of the path.
 * @param right The right part of the path.
 * 
 * @return The joined path.
 */
std::string joinPath(
    const std::string &left,
    const std::string &right
)
{
    const char SLASH = '/';
    if (left.empty()) return (right);
    if (right.empty()) return (left);

    const bool leftEndsWithSlash = left[left.length() - 1] == SLASH;
    const bool rightStartsWithSlash = right[0] == SLASH;

    if (leftEndsWithSlash && rightStartsWithSlash)
        return (left + right.substr(1));
    if (!leftEndsWithSlash && !rightStartsWithSlash)
        return (left + toStr(SLASH) + right);

    return (left + right);
}