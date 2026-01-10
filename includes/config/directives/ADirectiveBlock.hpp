#ifndef A_DIRECTIVE_BLOCK_HPP
# define A_DIRECTIVE_BLOCK_HPP

# include <map>
# include <stdint.h>
# include <string>
# include <vector>

# include "ConfigValue.hpp"

namespace cfg
{
	class ADirectiveBlocks
	{
	protected:
		std::vector<ConfigValue<std::string> > indexes_;
		std::map<uint16_t, ConfigValue<std::string> > errorPages_;
		ConfigValue<std::string> root_;
		ConfigValue<bool> autoIndex_;

	public:
		ADirectiveBlocks();
		virtual ~ADirectiveBlocks();

		// ===== Getters =====

		const std::vector<ConfigValue<std::string> > &getIndexes() const;
		const std::map<uint16_t, ConfigValue<std::string> > &getErrorPages() const;
		const ConfigValue<std::string> &getRoot() const;
		const ConfigValue<bool> &getAutoIndex() const;

		// ===== Setters =====

		void setRoot(const ConfigValue<std::string> &root);
		void setAutoIndex(const ConfigValue<bool> &autoIndex);

		// ===== Adders =====

		void addErrorPage(uint16_t code, const ConfigValue<std::string> &path);
		void addIndexes(
			const std::vector<ConfigValue<std::string> > &files);

		// ===== Debug =====
		virtual void debugPrint() const = 0;
	};
}

#endif
