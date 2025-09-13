// ===== Standard includes =====
#include <iostream>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

// ===== Custom includes =====
#include "Tokenizer.hpp"
#include "utils.hpp"

/**
 * @brief Load the content of a file into a string.
 * 
 * @param path (const std::string&): The path to the file.
 * 
 * @throws std::runtime_error if the file cannot be opened.
 * 
 * @return (std::string): The content of the file.
 **/
std::string loadFile(const std::string& path)
{
    std::ifstream file(path.c_str());

    if (!file.is_open())
    throw std::runtime_error(std::string(ERROR) + " Could not open config file: " + path);

    std::stringstream buffer;
    buffer << file.rdbuf();
	file.close();
    return (buffer.str());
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
	// Check for correct number of arguments
	if (argc != 2)
	{
		std::cerr	<< RED << ERROR << RESET << SPACE
					<< "Usage: " << YELLOW << argv[0] << SPACE
					<< "<config_file>" << RESET << std::endl;
		return (1);
	}

    try {
        std::string source = loadFile(argv[1]);

        Tokenizer lexer(source);
		std::cout << lexer.toString();
    }
    catch (const std::exception& e)
	{
        std::cerr << e.what() << std::endl;
    }
}

