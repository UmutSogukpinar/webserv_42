// ===== Standard includes =====

#include <iostream>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <cstdlib>

// ===== Custom includes =====

#include "config/parser/Tokenizer.hpp"
#include "config/parser/Parser.hpp"
#include "Server.hpp"
#include "utils.hpp"

// Log file paths
const char* const ACCESS_LOG_PATH = "access.log";

// Log stream declaration
std::ofstream g_accessLog;

// === Function declarations ===
static bool open_log_file();
static std::string loadFile(const std::string &path);
static cfg::Config *parseConfig(
    const std::string& source,
    const std::string& filename
);

// ====== Entrypoint of the program ======
int main(int argc, char **argv)
{
    cfg::Config * config = NULL;

    // Open log file
    if (!open_log_file())
        return (EXIT_FAILURE);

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

        // Parse configuration file
        config = parseConfig(source, argv[1]);
    }
    catch (const std::exception &e)
    {
        std::cerr << RED << ERROR << RESET << SPACE
					<< e.what() << std::endl;

		g_accessLog.close();
		return (EXIT_FAILURE);
    }

    // ====== Start HTTP Server ======
    try
    {
        http::Server server(*config);
        server.run();
    }
    catch (const std::exception &e)
    {
        std::cerr << RED << ERROR << RESET << SPACE
                  << "Server error: " << e.what() << std::endl;
        g_accessLog.close();
        delete config;
        return (EXIT_FAILURE);
    }

    g_accessLog.close();
    delete config;
    return (EXIT_SUCCESS);
}

// ========= Functions =========

/**
 * @brief Load the content of a file into a string.
 *
 * @param path (const std::string&): The path to the file.
 *
 * @throws std::runtime_error if the file cannot be opened.

 * @return (std::string): The content of the file.
 **/
static std::string loadFile(const std::string &path)
{
    std::ifstream file(path.c_str());

    if (!file.is_open())
    {
        std::string error_msg = "Could not open config file: ";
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
static cfg::Config *parseConfig(
    const std::string& source,
    const std::string& filename
)
{
    Tokenizer* lexer = NULL;
    cfg::Parser* parser = NULL;
    cfg::Config* config = NULL;

    try
    {
        // execute tokenizer & parser
        config = new cfg::Config();
        lexer = new Tokenizer(source, filename);
        parser = new cfg::Parser(*config, *lexer);
		delete lexer;
        delete parser;
        config->debugPrint();
        config->validate();
        return (config);
    }
    catch (const std::exception& e)
    {
        if (lexer)
            delete lexer;
        if (parser)
            delete parser;
        if (config)
            delete config;
        // Rethrow
        throw ;
    }
}

/**
 * Opens the access log file for writing.
 *
 * The file is opened in write-only mode and truncated if it already exists.
 * If the file cannot be opened (e.g. missing directory or permission issues),
 * an error message is printed to stderr and the function returns false.
 *
 * @return (bool): true  if the log file was successfully opened 
 *                  otherwise returns false
 */
static bool open_log_file()
{
    g_accessLog.open(ACCESS_LOG_PATH, std::ios::out | std::ios::trunc);

    if (!g_accessLog.is_open())
    {
        std::cerr << "Failed to open log files" << std::endl;
        return (false);
    }

    return (true);
}
