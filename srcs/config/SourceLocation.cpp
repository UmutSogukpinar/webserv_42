// ===== Standard includes =====
#include "../../includes/config/SourceLocation.hpp"

// * ========== Constructors ==========

SourceLocation::SourceLocation()
    : file_(), line_(0), column_(0)
{}

SourceLocation::SourceLocation(const std::string & file, size_t line, size_t column)
    : file_(file), line_(line), column_(column)
{}

SourceLocation::SourceLocation(const Token &token, const std::string & file)
: file_(file), line_(token.getLine()), column_(token.getColumn()) {}

// Destructor
SourceLocation::~SourceLocation() {}

// ========== Getters ==========

const std::string& SourceLocation::getFile() const
{
    return (file_);
}

size_t SourceLocation::getLine() const
{
    return (line_);
}

size_t SourceLocation::getColumn() const
{
    return (column_);
}

// ========== Setters ==========

void SourceLocation::setFile(const std::string& file)
{
    file_ = file;
}

void SourceLocation::setLine(size_t line)
{
    line_ = line;
}

void SourceLocation::setColumn(size_t column)
{
    column_ = column;
}
