#ifndef SOURCE_LOCATION_HPP
# define SOURCE_LOCATION_HPP

# include <cstddef>
# include <string>

class SourceLocation
{
  private:
    std::string file_;
    size_t      line_;
    size_t      column_;

  public:

	// Constructors
    SourceLocation();
    SourceLocation(const std::string& file, size_t line, size_t column);

	~SourceLocation();

    // Getters
    const std::string& getFile() const;
    size_t getLine() const;
    size_t getColumn() const;

    // Setters
    void setFile(const std::string& file);
    void setLine(size_t line);
    void setColumn(size_t column);


};

#endif
