#ifndef CONFIG_CONSTANTS_HPP
# define CONFIG_CONSTANTS_HPP

namespace config_defaults
{
    static const char IP[] = "0.0.0.0";
    static const int PORT = 8080;
    static const char ROOT[] = "/";
    static const char INDEX[] = "index.html";

    static const int MIN_PORT = 1;
    static const int MAX_PORT = 65535;
}

#endif
