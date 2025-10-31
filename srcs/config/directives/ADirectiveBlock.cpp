#include "../../includes/cfg/directives/ADirectiveBlock.hpp"
#include <sstream>
#include <stdexcept>

// ===== Getters =====

const std::vector<std::string>& cfg::ADirectiveBlocks::getIndexes() const
{
    return (indexes_);
}

const std::map<uint16_t, std::string>& cfg::ADirectiveBlocks::getErrorPages() const
{
    return (errorPages_);
}

const std::string& cfg::ADirectiveBlocks::getRoot() const
{
    return (root_);
}

bool cfg::ADirectiveBlocks::isAutoIndex() const
{
	return (autoIndex_);
}

// ===== Setters =====

/**
 * @brief Set the index files for the server.
 * 
 * @param files (const std::vector<std::string>&): The list of index files.
 * 
 * @throws std::runtime_error on invalid index file names or duplicates.
 */
void cfg::ADirectiveBlocks::setIndexes(const std::vector<std::string>& files)
{
    if (files.empty())
        throw std::runtime_error("index directive requires at least one parameter");

    for (std::vector<std::string>::const_iterator it = files.begin();
         it != files.end(); ++it)
    {
        const std::string& file = *it;

        // Empty check
        if (file.empty())
            throw std::runtime_error("empty value in 'index' directive");

        // Invalid character check (space, quote, etc.)
        for (size_t i = 0; i < file.size(); ++i)
        {
            char c = file[i];
            if (c == ' ' || c == '"' || c == '\'' || c == ';' || c == '{' || c == '}')
            {
                std::ostringstream oss;
                oss << "invalid character '" << c << "' in 'index' directive";
                throw std::runtime_error(oss.str());
            }
        }

        // Duplicate prevention
        for (std::vector<std::string>::const_iterator dup = indexes_.begin();
             dup != indexes_.end(); ++dup)
        {
            if (*dup == file)
                throw std::runtime_error("duplicate entry '" + file + "' in 'index' directive");
        }

        indexes_.push_back(file);
    }
}

/**
 * @brief Set the indexes for the directive block.
 * 
 * @param root (const std::string&): The root path to set.
 * 
 * @throws std::runtime_error on invalid path.
 */
void cfg::ADirectiveBlocks::setRoot(const std::string& root)
{
    if (root.empty())
        throw std::runtime_error("missing path in 'root' directive");

    // Check for invalid characters
    for (size_t i = 0; i < root.size(); ++i)
    {
        char c = root[i];
        if (c == ' ' || c == '"' || c == '\'' || c == ';' || c == '{' || c == '}')
        {
            std::ostringstream oss;
            oss << "invalid character '" << c << "' in 'root' directive";
            throw std::runtime_error(oss.str());
        }
    }

    root_ = root;
}

void cfg::ADirectiveBlocks::setAutoIndex(bool autoIndex)
{
	autoIndex_ = autoIndex;
}

// ===== Adders =====

/**
 * @brief Add an error page mapping.
 * 
 * @param code (uint16_t): The HTTP error code.
 * @param path (const std::string&): The path to the error page.
 */
void cfg::ADirectiveBlocks::addErrorPage(uint16_t code, const std::string& path)
{
    errorPages_[code] = path;
}
