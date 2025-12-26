// ===== Standard includes =====

#include <iostream>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <cstdlib>

// ===== Custom includes =====

#include "config/parser/Tokenizer.hpp"
#include "utils.hpp"


// Log file paths
const char *const ACCESS_LOG_PATH = "logs/access.log";

// Log stream declaration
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
void parseConfig(const std::string& source, const std::string& filename)
{
    Tokenizer* lexer = NULL;

    try
    {
        // Create tokenizer
        lexer = new Tokenizer(source, filename);
		delete lexer;
    }
    catch (const std::exception& e)
    {
        if (lexer)
            delete lexer;

        // Rethrow
        throw ;
    }
}


int main(int argc, char **argv)
{
    // Open log files with truncate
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


    try
    {
        // Load configuration file content into a string
        std::string source = loadFile(argv[1]);
        
        // Parse configuration
        parseConfig(source, argv[1]);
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
