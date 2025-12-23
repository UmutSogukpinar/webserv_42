#ifndef CONFIG_VALUE_HPP
# define CONFIG_VALUE_HPP

# include <string>

# include "SourceLocation.hpp"

template <typename T>
class ConfigValue
{
  private:

	T value_;
	SourceLocation loc_;

  public:

	ConfigValue()
		: value_(), loc_()
	{}


	ConfigValue(const T &value, const SourceLocation &loc)
		: value_(value), loc_(loc)
	{}

	// ========== Getters ==========

	const T &getValue() const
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
