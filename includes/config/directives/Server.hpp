#ifndef CFG_SERVER_HPP
# define CFG_SERVER_HPP

# include <stdint.h>
# include <string>
# include <vector>

# include "ADirectiveBlock.hpp"
# include "config/directives/Location.hpp"

namespace cfg
{
	class Server : public ADirectiveBlocks
	{
	private:

		std::vector<ConfigValue<std::pair<std::string, uint16_t> > > listen_;
		std::vector<ConfigValue<std::string> > serverNames_;
		ConfigValue<std::size_t> clientMaxBodySize_;
		std::vector<cfg::Location> locations_;

	public:

		// ===== Constructors / Destructor =====

		Server();
		~Server();

		// ===== Getters =====

		const std::vector<ConfigValue<
							std::pair<std::string, uint16_t> 
									> > 
		& getListen() const;

		const std::vector<ConfigValue<std::string> > &getServerNames() const;
		const std::vector<cfg::Location> &getLocations() const;
		const ConfigValue<std::size_t> &getClientMaxBodySize() const;

		// ===== Setters =====

		void addListen(const ConfigValue<std::pair<std::string, uint16_t> > &entry);
		void addServerName(const ConfigValue<std::string> &name);
		void setClientMaxBodySize(const ConfigValue<std::size_t> &size);

		// ===== Adders =====

		void addLocation(const cfg::Location &location);

		// ===== Debug =====

		void debugPrint() const;
	};
}

#endif
