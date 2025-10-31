// ===== Standard includes =====
#include <iostream>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <cstdlib>

// ===== Custom includes =====
#include "cfg/parser/Tokenizer.hpp"
#include "utils.hpp"
#include "cfg/parser/Parser.hpp"
#include "cfg/Config.hpp"

// Log file paths
const char *const ACCESS_LOG_PATH = "logs/access.log";

// Log stream declarations

std::ofstream g_accessLog;

// ========= Functions =========

/**
 * @brief Load the content of a file into a string.
 *
 * @param path (const std::string&): The path to the file.
 *
 * @throws std::runtime_error if the file cannot be opened.

 * @return (std::string): The content of the file.
 **/
std::string loadFile(const std::string &path)
{
    std::ifstream file(path.c_str());

    if (!file.is_open())
    {
        std::string error_msg = std::string(ERROR);
        error_msg += " Could not open config file: ";
        error_msg += path;
        throw std::runtime_error(error_msg);
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    file.close();
    return (buffer.str());
}

/**
 * @brief Parse the configuration from a source string.
 *
 * @param source (const std::string&): The configuration source string.
 * @param filename (const std::string&): The name of the configuration file (for error reporting).
 *
 * @throws std::runtime_error on parsing errors.
 *
 * @return (cfg::Config): The parsed configuration object.
 **/
cfg::Config parseConfig(const std::string& source, const std::string& filename)
{
    cfg::Config config;
    cfg::Parser* parser = NULL;
    Tokenizer* lexer = NULL;

    try
    {
        // Create tokenizer
        lexer = new Tokenizer(source, filename);

        // Parse configuration
        parser = new cfg::Parser(*lexer);
        config = parser->getConfig();
        delete parser;
        delete lexer;

        return (config);
    }
    catch (const std::exception& e)
    {
        if (parser)
            delete parser;
        if (lexer)
            delete lexer;

        // Rethrow
        throw ;
    }
}


/**
 * @brief Entry point of the application.
 *
 * This function initializes the server with the provided configuration file
 * and starts the server.
 *
 * @param argc (int): Argument count.
 * @param argv (char **): Argument vector.
 *
 * @return (int): Exit status code.
 */
int main(int argc, char **argv)
{
    // Open log files with truncate mode (clear previous content)
    g_accessLog.open(ACCESS_LOG_PATH, std::ios::out | std::ios::trunc);

    if (!g_accessLog.is_open())
    {
        std::cerr << "Failed to open log files" << std::endl;
        return (EXIT_FAILURE);
    }

    // Check for correct number of arguments
    if (argc != 2)
    {
        std::cerr << RED << ERROR << RESET << SPACE
                  << "Usage: " << YELLOW << argv[0] << SPACE
                  << "<config_file>" << RESET << std::endl;

        return (EXIT_FAILURE);
    }

    cfg::Config config;

    try
    {
        // Load configuration file content into a string
        std::string source = loadFile(argv[1]);
        
        // Parse configuration
        config = parseConfig(source, argv[1]);
        config.debugPrint();
    }
    catch (const std::exception &e)
    {
        std::cerr << RED << ERROR << RESET << SPACE
					<< e.what() << std::endl;

		g_accessLog.close();

		return (EXIT_FAILURE);
    }

    g_accessLog.close();

    return (EXIT_SUCCESS);
}
