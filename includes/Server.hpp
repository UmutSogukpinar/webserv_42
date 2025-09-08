#ifndef SERVER_HPP
# define SERVER_HPP

# include <string>
# include <iostream>

// ! IMPORTANT REFACTORING NOTE ! //
// TODO: Move hpp files to their corresponding folders instead of putting everything in includes/

// ========= namespace http =========

namespace http {

	class Server
	{
		private:
			std::string	configFile_;

		public:
			// ? Do we need rule of three here?
			// ========= Constructors & Destructor =========

			Server(const std::string &configFile);
			~Server();

			// ========= Methods =========
			
			void	run();
	};
}

#endif
