#ifndef CFG_SERVER_HPP
# define CFG_SERVER_HPP

# include <stdint.h>
# include <string>
# include <vector>

# include "ACommonDirectives.hpp"
# include "config/directives/Location.hpp"
# include "config/directives/ListenDirective.hpp"


namespace cfg
{
	class Server : public ACommonDirectives
	{
	private:

		std::vector<ConfigValue<ListenDirective> >	listen_;
		std::vector<ConfigValue<std::string> >		serverNames_;
		ConfigValue<std::size_t>					clientMaxBodySize_;
		std::vector<cfg::Location>					locations_;
		SourceLocation								srcLoc_;

	public:

		// ===== Constructors / Destructor =====

		Server(SourceLocation sourceLocation);
		~Server();

		// ===== Getters =====

		const std::vector<ConfigValue<ListenDirective> >
		& getListen() const;
		std::vector<cfg::ListenDirective> getListenDirectives() const;

		std::vector<std::string> cfg::Server::getServerNames() const;
		const std::vector<cfg::Location> & getLocations() const;
		const ConfigValue<std::size_t> & getClientMaxBodySize() const;

		const SourceLocation & getSrcLoc() const;

		// ===== Setters =====

		void addListen(const ConfigValue<ListenDirective> &entry);
		void addServerName(const ConfigValue<std::string> &name);
		void setClientMaxBodySize(const ConfigValue<std::size_t> &size);

		// ===== Adders =====

		void addLocation(const cfg::Location &location);

		// ===== Debug =====

		void debugPrint() const;

		// ===== Validation =====
		void validate() const;

		// ===== Resolution =====
		void resolveDirectives();

	};
}

#endif
