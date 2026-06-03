#ifndef CFG_SERVER_HPP
# define CFG_SERVER_HPP

// ===== Built-in includes =====
# include <stdint.h>

// ===== Custom includes =====
# include "ACommonDirectives.hpp"
# include "Location.hpp"
# include "ListenDirective.hpp"


namespace cfg
{
	class Server : public ACommonDirectives
	{
	private:

		std::vector<ConfigValue<ListenDirective> >	listens_;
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

		std::vector<std::string> getServerNames() const;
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

		// ===== Setting defaults =====

        void setDefaults();

		// ===== Cascading =====

		void cascade();

		// ===== Validation =====

		void validate() const;


        // =========== Utils of setDefaults() ===========

        void setDefaultIndexes();
        void setDefaultLocations();
        void setDefaultListens();

	};
}

#endif
