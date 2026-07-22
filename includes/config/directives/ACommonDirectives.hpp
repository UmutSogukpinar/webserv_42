#ifndef A_DIRECTIVE_BLOCK_HPP
# define A_DIRECTIVE_BLOCK_HPP

// ===== Built-in includes =====
# include <map>
# include <string>
# include <vector>
#include <stdint.h>

// ===== Custom includes =====
# include "../ConfigValue.hpp"

namespace cfg
{
	class ACommonDirectives
	{
	protected:

		// ==== common attributes of server and location directives ====

		std::vector<ConfigValue<std::string> > indexes_;
		std::map<uint16_t, ConfigValue<std::string> > errorPages_;
		ConfigValue<std::string> root_;
		ConfigValue<bool> autoIndex_;

		// ======== state flags ========

		bool isRootSet_;
		bool isAutoIndexSet_;

	public:
		ACommonDirectives();
		virtual ~ACommonDirectives();

		// ========== Getters ==========

		const std::vector<ConfigValue<std::string> > &getIndexes() const;
		const std::map<uint16_t, ConfigValue<std::string> > &getErrorPages() const;
		const ConfigValue<std::string> &getRoot() const;
		const ConfigValue<bool> &getAutoIndex() const;

		bool getIsRootSet() const;
		bool getIsAutoIndexSet() const;

		// ========== Setters ==========

		void setRoot(const ConfigValue<std::string> &root);
		void setAutoIndex(const ConfigValue<bool> &autoIndex);

		void setRootSet(bool isRootSet);
		void setAutoIndexSet(bool isAutoIndexSet);

		// ========== Adders ==========

		void addErrorPage(uint16_t code, const ConfigValue<std::string> &path);
		void addIndexes(const std::vector<ConfigValue<std::string> > &files);

		// ========== Debug ==========
		virtual void debugPrint() const = 0;
	};
}

#endif
