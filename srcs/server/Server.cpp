#include "Server.hpp"
#include "utils.hpp"

// ================== Constructors & Destructor ==================

/**
 * @brief Constructor for the Server class.
 *
 * Initializes the server with the given configuration file.
 *
 * @param configFile (string): The path to the configuration file.
 */
http::Server::Server(const std::string &configFile) : configFile_(configFile)
{
	std::cout	<< BLUE << INFO << RESET << SPACE
				<< "Server created with config file: "
				<< YELLOW << configFile_ << RESET << std::endl;
	// TODO: Initialization code if needed
}

/**
 * @brief Destructor for the Server class.
 *
 * Cleans up resources used by the server.
 */
http::Server::~Server()
{
	std::cout	<< RED << SHUTDOWN << RESET << SPACE
				<< "Server destroyed." << std::endl;
	// TODO: Cleanup resources if needed
}


// =========================== Methods ===========================

/**
 * @brief Runs the server.
 *
 * This function starts the server loop and listens for requests.
 *
 * @return void
 */
void http::Server::run()
{
	std::cout	<< GREEN << RUNNING << RESET << SPACE
				<< "Server is running..." << std::endl;

	// TODO: Server run logic implementation
}
