#include <string>
#include <exception>

#include "utils.hpp"

std::string quote(const std::string& text)
{
    return ("\"" + text + "\"");
}

void errorSimple(const std::string& msg)
{
    throw std::runtime_error(std::string(ERROR) + SPACE + msg);
}
