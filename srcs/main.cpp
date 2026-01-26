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
const char * const ACCESS_LOG_PATH = "access.log";

// Log stream declaration
std::ofstream g_accessLog;

// ====== Function declarations ======

static bool open_log_file();
static std::string loadFile(const std::string &path);
static cfg::Config *parseConfig(
    const std::string& source,
    const std::string& filename
);
static cfg::Config * createConfig(const char * configFilePath);
// static void startHttpServer(cfg::Config * config);

// ====== Entrypoint of the program ======
int main(int argc, char **argv)
{
    cfg::Config * config = NULL;
    char * program = argv[0];

    // Open log file
    if (!open_log_file())
        return (EXIT_FAILURE);

    // Check for correct number of arguments
    if (argc != 2)
    {
        std::cerr << RED << ERROR << RESET << SPACE
                  << "Usage: " << YELLOW << program << SPACE
                  << "<config_file>" << RESET << "\n";

        return (EXIT_FAILURE);
    }

    char * configFilePath = argv[1];

    try
    {
        config = createConfig(configFilePath);
    }
    catch (const std::exception& e) 
    {
		g_accessLog.close();
		return (EXIT_FAILURE);
    }

    // ====== Start HTTP Server ======
    // try
    // {
    //     startHttpServer(config);
    // } 
    // catch (const std::exception& e)
    // {
    //     g_accessLog.close();
    //     delete config;
    //     return (EXIT_FAILURE);
    // }

    g_accessLog.close();
    delete config;
    return (EXIT_SUCCESS);
}

// * ========= Functions =========

/**
 * @brief Starts the HTTP server using the provided configuration.
 *
 * @param config (cfg::Config *): A pointer to the configuration object
 *                                used to initialize the server.
 *
 * @throws std::exception if the server fails to start or encounters
 *                        an error during execution.
 */
// static void startHttpServer(cfg::Config * config)
// {
//     http::Server * server = NULL;
//     try
//     {
//         server = new http::Server(*config);
//         server->run();
//     }
//     catch (const std::exception &e)
//     {
//         std::cerr << RED << ERROR << RESET << SPACE
//                   << "Server error: " << e.what() << "\n";

//         if (server) delete server;

//         throw ;
//     }

//     if (server) delete server;
// }

/**
 * @brief Loads, parses, resolves, and validates a configuration file.
 *
 * This function represents the complete configuration initialization
 * pipeline. Any failure during file loading, parsing, directive
 * resolution, or validation is considered fatal and results in an
 * exception being thrown.
 *
 * @param configFilePath Path to the configuration file.
 *
 * @throws std::runtime_error
 *         If the file cannot be read, parsed, resolved, or validated.
 *
 * @return cfg::Config*
 *         Pointer to a fully initialized configuration object.
 *         Ownership is transferred to the caller.
 */
static cfg::Config * createConfig(const char * configFilePath)
{
    cfg::Config * config = NULL;

    try
    {
        // Load configuration file content into a string
        std::string fileContent = loadFile(configFilePath);

        // Parse configuration file
        config = parseConfig(fileContent, configFilePath);

        // resolve directives
        config->resolveDirectives();

        // validate final form of config
        config->validate();

        // debug
        config->debugPrint();

        return (config);
    }
    catch (const std::exception &e)
    {
        std::cerr   << RED << ERROR << RESET 
                    << SPACE << e.what() << "\n";
		throw ;
    }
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

    // ====== execute tokenizer & parser ======
    try
    {
        config = new cfg::Config();
        lexer = new Tokenizer(source, filename);
        parser = new cfg::Parser(*config, *lexer);
		delete lexer;
        delete parser;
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
