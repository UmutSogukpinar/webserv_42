#ifndef RESPONSE_HPP
# define RESPONSE_HPP

// ======= Standard includes =======
# include <string> 
# include <map>

namespace http
{
	class Response
	{
		// ========== Attributes ==========
		
		private:
			int									statusCode_;
			std::string							body_;
			std::string							reasonPhrase_; // ? what even is this
			std::map <int, std::string>			statusMap_;
			std::map <std::string, std::string>	headers_;

		public:
			// ===== Constructors / Destructors =====
			Response();
			~Response();

			// ========== Methods ==========

			std::string	build() const;
			void 		setStatus(int statusCode);
			void 		setBody(const std::string &body);
			void 		setHeader(const std::string &key, const std::string &value);

		private:

			// ========== Methods ==========

			void initStatusCode();
			std::string getReasonPhrase(int statusCode) const;
			std::string buildDefaultErrorPage(int statusCode) const;
			

	};
}
	
#endif
