#ifndef RESPONSE_HPP
# define RESPONSE_HPP

# include <string>
# include <map>

namespace http
{
	class Response
	{
		private:
			int			statusCode_;
			std::string	body_;
			std::string	reasonPhrase_; // ? what even is this
			std::map	<std::string, std::string> headers_;

		public:
			// ===== Constructors / Destructors =====
			Response();
			~Response();

			// ===== Methods =====
			std::string	build() const;
			void 		setStatus(int statusCode);
			void 		setHeader(const std::string &key, const std::string &value);
			void 		setBody(const std::string &body);
	};
}
	
#endif
