#ifndef CONFIG_VALUE_HPP
# define CONFIG_VALUE_HPP

// ===== Standard includes =====
# include "SourceLocation.hpp"
# include "parser/Token.hpp"

template <typename T>
class ConfigValue
{
  private:

	T value_;
	SourceLocation loc_;

  public:

	// ========== Constructors ==========

	ConfigValue()
		: value_(), loc_()
	{}

	ConfigValue(const T &value)
		: value_(value), loc_()
	{}

	ConfigValue(const T &value, const SourceLocation &loc)
		: value_(value), loc_(loc)
	{}

	ConfigValue(const T &value, const Token &tok, std::string file)
		:  value_(value),  
			loc_(
				file, 
				tok.getLine(), 
				tok.getColumn()
			)
	{}

	
	// ========== Getters ==========

	const T &getValue() const
	{
		return (value_);
	}

	T &getNonConstantValue()
	{
		return (value_);
	}


	const SourceLocation &getLocation() const
	{
		return (loc_);
	}


	// ========== Setters ==========

	void setValue(const T &value)
	{
		value_ = value;
	}


	void setLocation(const SourceLocation &loc)
	{
		loc_ = loc;
	}
};

#endif
