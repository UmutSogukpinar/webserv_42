#include <string>

/**
 * @brief Wraps a string in double quotes.
 *
 * @param text (string): The input string to quote.
 *
 * @return A new string enclosed in double quotes.
 */
std::string quote(const std::string& text)
{
    return ("\"" + text + "\"");
}
