#include "Server.hpp"
#include "Utils.hpp"

/**
 * @brief Entry point of the application.
 *
 * This function initializes the server with the provided configuration file
 * and starts the server.
 *
 * @param argc Argument count.
 * @param argv Argument vector.
 * @return int Exit status code.
 */
int	main(int argc, char **argv)
{
	// Check for correct number of arguments
	if (argc != 2)
	{
		std::cerr	<< RED << "[ERROR] " << RESET
					<< "Usage: " << YELLOW << argv[0]
					<< " <config_file>" << RESET << std::endl;
		return (1);
	}

	// Initialize the server with the provided config file
	std::string	configFile = argv[1];
	Server		server(configFile);

	// Run the server
	server.run();

	return (0);
}
