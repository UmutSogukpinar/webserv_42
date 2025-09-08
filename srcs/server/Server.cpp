#include "Server.hpp"
#include "Utils.hpp"

/**
 * @brief Constructor for the Server class.
 *
 * Initializes the server with the given configuration file.
 *
 * @param configFile The path to the configuration file.
 */
Server::Server(const std::string &configFile) : configFile_(configFile)
{
	std::cout	<< BLUE << "[INFO] " << RESET
				<< "Server created with config file: "
				<< YELLOW << configFile_ << RESET << std::endl;
	// TODO: Initialization code if needed
}

/**
 * @brief Destructor for the Server class.
 *
 * Cleans up resources used by the server.
 */
Server::~Server()
{
	std::cout	<< RED << "[SHUTDOWN] " << RESET
				<< "Server destroyed." << std::endl;
	// TODO: Cleanup resources if needed
}

/**
 * @brief Runs the server.
 *
 * This function starts the server loop and listens for requests.
 *
 * @return void
 */
void Server::run()
{
	std::cout	<< GREEN << "[RUNNING] " << RESET
				<< "Server is running..." << std::endl;

	// TODO: Server run logic implementation
}
