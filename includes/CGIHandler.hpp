#ifndef CGI_HANDLER_HPP
# define CGI_HANDLER_HPP

#include <string>
#include <map>

// Forward declarations
namespace http { class Request; }
namespace cfg { class Location; }

class CGIHandler
{
    private:
        std::map<std::string, std::string> envVariables_;
	
        std::string	root_;
        std::string	scriptName_;
		std::string scriptPath_;
        std::string	pathInfo_;
        std::string	queryString_;

        std::string	scriptExtension_;
        std::string	cgiPass_;

		std::string	cookies_;

        std::string	output_;
        std::string	errorOutput_;

        const http::Request    *request_;
        const cfg::Location    *location_;

        int     inputPipe_[2];
        int     outputPipe_[2];

        char    **argv_;
        char    **envp_;

        pid_t   cgiPid_;

    public:
        CGIHandler();
        CGIHandler(
            const http::Request* request,
            const cfg::Location* location
        );
        ~CGIHandler();

        void run();

        const std::string &getOutput() const;
        const std::string &getErrorOutput() const;

    private:
        void parseLocationAndRequest();
		
		bool parsePathInfo();
		bool CGIHandler::findScriptEnd(
			std::size_t &endPos,
			std::size_t &extensionStartPos
		);

        void buildEnvVariables();
        void executeScript();
		void setupScriptPath();

		// ============ Utils of buildEnvVariables() ============
		void addContentEnvVariables();
		void addHeaderEnvVariables();

        // ========= utils of destructor =========
        void closeFd(int& fd);
        void closePipe(int pipeFd[2]);
        void closePipes();
        void freeResources();


};
#endif