#include "Server.hpp"
#include "utils.hpp"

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
int	main(int argc, char **argv)
{
	// Check for correct number of arguments
	if (argc != 2)
	{
		std::cerr	<< RED << ERROR << RESET << SPACE
					<< "Usage: " << YELLOW << argv[0] << SPACE
					<< "<config_file>" << RESET << std::endl;
		return (1);
	}

	// Initialize the server with the provided config file
	std::string	configFile = argv[1];
	http::Server server(configFile);

	// Run the server
	server.run();

	return (0);
}
