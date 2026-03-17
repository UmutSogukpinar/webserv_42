// ======= Custom includes =======
#include "../../../includes/config/directives/ACommonDirectives.hpp"

// ========== Constructor & Destructor ==========

cfg::ACommonDirectives::ACommonDirectives()
    : 
	autoIndex_(ConfigValue<bool>(false, SourceLocation())),
	isRootSet_(false),
	isAutoIndexSet_(false)
	{}

cfg::ACommonDirectives::~ACommonDirectives() {}

// * ==================== Getters ====================

const std::vector<ConfigValue<std::string> >&
cfg::ACommonDirectives::getIndexes() const
{
    return (indexes_);
}

const std::map<uint16_t, ConfigValue<std::string> >&
cfg::ACommonDirectives::getErrorPages() const
{
    return (errorPages_);
}

const ConfigValue<std::string>&
cfg::ACommonDirectives::getRoot() const
{
    return (root_);
}

const ConfigValue<bool>&
cfg::ACommonDirectives::getAutoIndex() const
{
    return (autoIndex_);
}

bool cfg::ACommonDirectives::getIsRootSet() const
{
	return (isRootSet_);
}

bool cfg::ACommonDirectives::getIsAutoIndexSet() const
{
	return (isAutoIndexSet_);
}

// * ==================== Setters ====================

void cfg::ACommonDirectives::setRoot(
    const ConfigValue<std::string>& root)
{
    root_ = root;
}

void cfg::ACommonDirectives::setAutoIndex(
    const ConfigValue<bool>& autoIndex)
{
    autoIndex_ = autoIndex;
}

void cfg::ACommonDirectives::setRootSet(bool isRootSet)
{
	isRootSet_ = isRootSet;
}

void cfg::ACommonDirectives::setAutoIndexSet(bool isAutoIndexSet)
{
	isAutoIndexSet_ = isAutoIndexSet;
}

// * ==================== Adders ====================

void cfg::ACommonDirectives::addErrorPage(
    uint16_t code,
    const ConfigValue<std::string>& path)
{
    errorPages_[code] = path;
}

void cfg::ACommonDirectives::addIndexes(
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
