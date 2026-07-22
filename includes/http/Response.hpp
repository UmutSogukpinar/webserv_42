#ifndef RESPONSE_HPP
# define RESPONSE_HPP

// ======= Built-in includes =======
# include <string> 
# include <map>
# include <vector>

namespace http
{
	class Response
	{
		// ========== Attributes ==========
		
		private:
			int									statusCode_;
			std::string							version_;
			std::string							body_;
			std::string							reasonPhrase_;
			std::map <int, std::string>			statusMap_;
			std::map <std::string, std::string>	headers_;
			std::vector <std::string>			setCookies_;

		public:
			// ===== Constructors / Destructors =====
			Response();
			~Response();

			// ========== Methods ==========

			std::string	build() const;
			void 		setStatus(int statusCode);
			void		setVersion(const std::string& version);
			void 		setBody(const std::string &body);
			void 		setHeader(const std::string &key, const std::string &value);
			void 		addSetCookie(const std::string &cookie);
			void 		setCookie(const std::string &name, const std::string &value);
			void		reset();

		private:

			// ========== Methods ==========

			void initStatusCode();
			std::string getReasonPhrase(int statusCode) const;
			std::string buildDefaultErrorPage(int statusCode) const;
			

	};
}
	
#endif
