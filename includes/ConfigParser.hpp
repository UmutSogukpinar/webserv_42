#ifndef CONFIG_PARSER_HPP
# define CONFIG_PARSER_HPP

#include <string>

class ConfigParser
{
	public:
		ConfigParser(const std::string &filename);
		~ConfigParser();

		void parse(); // placeholder

	private:
		std::string filename_;
};

#endif
