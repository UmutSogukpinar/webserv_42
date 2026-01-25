#include "../../../includes/config/directives/ADirectiveBlock.hpp"

// ===== Constructor & Destructor =====

cfg::ADirectiveBlocks::ADirectiveBlocks()
    : 
	autoIndex_(ConfigValue<bool>(false, SourceLocation())),
	isRootSet_(false),
	isAutoIndexSet_(false)
	{}

cfg::ADirectiveBlocks::~ADirectiveBlocks() {}

// * ==================== Getters ====================

const std::vector<ConfigValue<std::string> >&
cfg::ADirectiveBlocks::getIndexes() const
{
    return (indexes_);
}

const std::map<uint16_t, ConfigValue<std::string> >&
cfg::ADirectiveBlocks::getErrorPages() const
{
    return (errorPages_);
}

const ConfigValue<std::string>&
cfg::ADirectiveBlocks::getRoot() const
{
    return (root_);
}

const ConfigValue<bool>&
cfg::ADirectiveBlocks::getAutoIndex() const
{
    return (autoIndex_);
}

bool cfg::ADirectiveBlocks::getIsRootSet() const
{
	return (isRootSet_);
}

bool cfg::ADirectiveBlocks::getIsAutoIndexSet() const
{
	return (isAutoIndexSet_);
}

// * ==================== Setters ====================

void cfg::ADirectiveBlocks::setRoot(
    const ConfigValue<std::string>& root)
{
    root_ = root;
}

void cfg::ADirectiveBlocks::setAutoIndex(
    const ConfigValue<bool>& autoIndex)
{
    autoIndex_ = autoIndex;
}

void cfg::ADirectiveBlocks::setRootSet(bool isRootSet)
{
	isRootSet_ = isRootSet;
}

void cfg::ADirectiveBlocks::setAutoIndexSet(bool isAutoIndexSet)
{
	isAutoIndexSet_ = isAutoIndexSet;
}

// * ==================== Adders ====================

void cfg::ADirectiveBlocks::addErrorPage(
    uint16_t code,
    const ConfigValue<std::string>& path)
{
    errorPages_[code] = path;
}

void cfg::ADirectiveBlocks::addIndexes(
    const std::vector<ConfigValue<std::string> > & files)
{
	// clear indexes_ vector
	indexes_.clear();

	// add elements into the indexes_ vector
    indexes_.insert(
        indexes_.end(),
        files.begin(),
        files.end()
    );
}
