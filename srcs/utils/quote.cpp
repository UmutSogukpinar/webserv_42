#include <string>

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
