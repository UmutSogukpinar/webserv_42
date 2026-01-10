#include "../../../includes/config/directives/ADirectiveBlock.hpp"

// ===== Constructor & Destructor =====

cfg::ADirectiveBlocks::ADirectiveBlocks()
    : autoIndex_(ConfigValue<bool>(false, SourceLocation()))
{}


cfg::ADirectiveBlocks::~ADirectiveBlocks()
{}


// ===== Getters =====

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


// ===== Setters =====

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


// ===== Adders =====

void cfg::ADirectiveBlocks::addErrorPage(
    uint16_t code,
    const ConfigValue<std::string>& path)
{
    errorPages_[code] = path;
}

void cfg::ADirectiveBlocks::addIndexes(
    const std::vector<ConfigValue<std::string> > & files)
{
    indexes_.insert(
        indexes_.end(),
        files.begin(),
        files.end()
    );
}
