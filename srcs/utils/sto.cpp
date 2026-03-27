#include "string"
#include "climits"
#include "stdexcept"

/**
 * @brief
 * Removes leading and trailing whitespace characters from a string.
 *
 * @details
 * - Whitespace includes spaces, tabs, newlines, carriage returns,
 *   form feeds, and vertical tabs.
 * - Does not modify the original string; returns a trimmed copy.
 *
 * @param str (std::string): Input string to be trimmed.
 *
 * @return (std::string): A new string with leading and trailing whitespace removed.
 */
std::string trim(const std::string &str)
{
    size_t start = 0;

    while (start < str.size() && std::isspace(static_cast<unsigned char>(str[start])))
        start++;

    if (start == str.size())
        return ("");

    size_t end = str.size() - 1;
    while (end > start && std::isspace(static_cast<unsigned char>(str[end])))
        end--;

    return (str.substr(start, end - start + 1));
}

/**
 * @brief
 * Converts a string to an integer.
 *
 * @details
 * - Handles optional '+' or '-' sign.
 * - Ignores leading and trailing whitespace.
 * - Stops parsing at the first non-digit character (except for a single '.' or 'f
 *
 * @throws std::invalid_argument if the string is not a valid integer.
 * @throws std::out_of_range if the value exceeds INT_MIN or INT_MAX.
 *
 * @param input (std::string): representing an integer value.
 *
 * @return (int): Parsed integer.
 */
int ft_stoi(const std::string &input)
{
    std::string str = trim(input);
    if (str.empty())
        throw std::invalid_argument("Empty string!");

    size_t i = 0;
    int sign = 1;

    if (str[i] == '-')
    {
        sign = -1;
        i++;
    }
    else if (str[i] == '+')
        i++;

    if (i >= str.size() || !std::isdigit(static_cast<unsigned char>(str[i])))
        throw std::invalid_argument("No digits found");

    long long acc = 0;
    bool dotSeen = false;
    bool hasDigit = false;
    int digit;
    unsigned char c;

    for (; i < str.size(); i++)
    {
        c = static_cast<unsigned char>(str[i]);

        if (std::isdigit(c))
        {
            digit = c - '0';
            if (acc > (INT_MAX - digit) / 10)
                throw std::out_of_range("Out of range");

            acc = acc * 10 + digit;
            hasDigit = true;
        }
        else if (c == '.' && !dotSeen)
        {
            dotSeen = true;
            while (i + 1 < str.size() &&
                   std::isdigit(static_cast<unsigned char>(str[i + 1])))
            {
                i++;
            }
            continue;
        }
        else if ((c == 'f' || c == 'F') && i == str.size() - 1) break;
        else
            throw std::invalid_argument("Invalid character in int");
    }

    if (!hasDigit)
        throw std::invalid_argument("No digits found");

    acc *= sign;

    if (acc < INT_MIN || acc > INT_MAX)
        throw std::out_of_range("Out of range");

    return (static_cast<int>(acc));
}

/**
 * @brief Converts all characters of a string to lowercase.
 *
 * @param str The input string to be converted.
 * 
 * @return A new string where all characters are in lowercase.
 */

std::string toLower(std::string str)
{
    for (std::string::iterator it = str.begin(); it != str.end(); ++it)
    {
        *it = static_cast<char>(std::tolower(static_cast<unsigned char>(*it)));
    }
    return (str);
}
