#ifndef SERVER_HPP
# define SERVER_HPP

# include <string>
# include <iostream>

// ! IMPORTANT REFACTORING NOTE ! //
// TODO: Move hpp files to their corresponding folders instead of putting everything in includes/

class Server
{
	private:
		std::string	configFile_;

	public:
		Server(const std::string &configFile);
		~Server();

		void	run();
};

#endif
