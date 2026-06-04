// ===== Custom includes =====
#include "../../../includes/config/parser/Parser.hpp"
#include "../../../includes/utils/utils.hpp"

// * ================================================
// * =========== Return Directive Parsing ===========
// * ================================================ 

// Forward Declarations
static bool isDigitsOnly(const std::string& s);
static bool isSupportedRedirectCode(int code);
static int parseStatusCode(
	const std::string& s,
	const Token& token,
	cfg::Parser* self
);

/**
 * @brief Parses the `return` directive inside a location block.
 *
 * Supported forms:
 * - return <code> <target>;
 *
 * @param loc    Location object to populate.
 * @param values Directive arguments.
 * @param token  Token used for precise error reporting.
 *
 * @throws std::runtime_error
 *         Thrown on missing arguments or invalid argument count.
 */
void cfg::Parser::parseRedirect(
	Location& loc,
	const std::vector<std::string>& values,
	const Token& token
)
{
	if (values.empty())
		errorAt(token, "missing arguments in 'return' directive");

	if (values.size() > 2)
		errorAt(token, "invalid number of arguments in 'return' directive");

	loc.setHasReturn(true);

	if (values.size() == 1)
	{
		parseReturnSingleArg(loc, values[0], token);
		return ;
	}
    loc.setHasRedirectUrl(true);
	parseReturnTwoArgs(loc, values[0], values[1], token);
}

/**
 * @brief Parses the two-argument form of the `return` directive.
 *
 * Handles directives of the form:
 * - return <status> <target>;
 *
 * @param loc     Location object to populate.
 * @param codeStr String representing the HTTP status code.
 * @param param   Redirect target.
 * @param token   Token used for precise error reporting.
 *
 * @throws std::runtime_error
 *         Thrown if the status code is invalid or the parameter is empty.
 */
void cfg::Parser::parseReturnTwoArgs(
	Location& loc,
	const std::string& codeStr,
	const std::string& param,
	const Token& token
)
{
	const int code = parseStatusCode(codeStr, token, this);

	if (param.empty())
		errorAt(token, "empty return parameter in 'return' directive");

	loc.setReturnCode(ConfigValue<int>(code, token, file_));
	loc.setRedirectUrl(ConfigValue<std::string>(param, token, file_));
}

/**
 * @brief Parses the single-argument form of the `return` directive.
 *
 * Single-argument `return` directives are rejected because redirects require
 * an explicit target.
 *
 * @param loc   Location object to populate.
 * @param value Single directive argument.
 * @param token Token used for precise error reporting.
 *
 * @throws std::runtime_error
 *         Thrown if the argument is empty or the status code is invalid.
 */
void cfg::Parser::parseReturnSingleArg(
	cfg::Location& loc,
	const std::string& value,
	const Token& token
)
{
	(void)loc;

	if (value.empty())
		errorAt(token, "empty return argument in 'return' directive");

	if (isDigitsOnly(value))
		errorAt(token, "missing redirect target in 'return' directive");

	errorAt(token, "invalid return directive format");
}

/**
 * @brief Checks whether a string contains only decimal digits.
 *
 * @param s Input string to test.
 *
 * @return true if the string is non-empty and contains only digits,
 *         false otherwise.
 */
static bool isDigitsOnly(const std::string& s)
{
	return (!s.empty() && s.find_first_not_of("0123456789") == std::string::npos);
}

static bool isSupportedRedirectCode(int code)
{
	return (
		code == HTTP_MOVED_PERMANENTLY ||
		code == HTTP_FOUND ||
		code == HTTP_SEE_OTHER ||
		code == HTTP_TEMPORARY_REDIRECT ||
		code == HTTP_PERMANENT_REDIRECT
	);
}

/**
 * @brief Parses and validates an HTTP status code or throws on failure.
 *
 * @param s     String representation of the HTTP status code.
 * @param token Token used for precise error reporting.
 * @param self  Pointer to the parser instance for error dispatch.
 *
 * @return The validated HTTP status code.
 *
 * @throws std::runtime_error
 *         Thrown if the status code is not numeric or out of range.
 */
static int parseStatusCode(
	const std::string& s,
	const Token& token,
	cfg::Parser* self
)
{
	int code = 0;

	try
	{
		code = ft_stoi(s);
	}
	catch (const std::exception&)
	{
		self->errorAt(
			token, 
			"invalid status code '" + s + "' in 'return' directive"
		);
	}

	if (!isSupportedRedirectCode(code))
		self->errorAt(token, "invalid status code in 'return' directive");
	
	return (code);
}
