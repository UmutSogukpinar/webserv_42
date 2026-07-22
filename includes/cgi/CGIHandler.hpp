#ifndef CGI_HANDLER_HPP
# define CGI_HANDLER_HPP

#include <string>
#include <map>
#include <cstddef>
#include <ctime>

// Forward declarations
namespace http { class Request; }
namespace cfg {class Location;}

namespace cgi
{
    static const char GATEWAY_INTERFACE_ENV[] = "GATEWAY_INTERFACE";
    static const char REQUEST_METHOD_ENV[] = "REQUEST_METHOD";
    static const char QUERY_STRING_ENV[] = "QUERY_STRING";
    static const char PATH_INFO_ENV[] = "PATH_INFO";
    static const char SCRIPT_NAME_ENV[] = "SCRIPT_NAME";
    static const char SCRIPT_FILENAME_ENV[] = "SCRIPT_FILENAME";
    static const char SERVER_PROTOCOL_ENV[] = "SERVER_PROTOCOL";
    static const char CONTENT_LENGTH_ENV[] = "CONTENT_LENGTH";
    static const char CONTENT_TYPE_ENV[] = "CONTENT_TYPE";
    static const char CGI_PASS[] = "CGI_PASS";
    static const char HTTP_COOKIE[] = "HTTP_COOKIE";

    static const char CGI_VERSION_1_1[] = "CGI/1.1";
}

class CGIHandler
{
    private:
        enum InputWriteResult
        {
            INPUT_WRITE_PROGRESS,
            INPUT_WRITE_BLOCKED,
            INPUT_WRITE_BROKEN
        };

        std::map<std::string, std::string> envVariables_;
        std::map<std::string, std::string> cgiExecutables_;
	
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
        std::size_t bodyWritten_;
        bool    inputClosed_;
        bool    outputClosed_;
        bool    childExited_;
        bool    immediateIoWork_;
        int     childStatus_;
        std::time_t startedAt_;

    public:

        // ==== Ctor & Dtor ====
        CGIHandler();
        ~CGIHandler();

        void run();
        void startAsync();
        bool writeInput();
        bool readOutput();
        bool isInputClosed() const;
        bool isOutputClosed() const;
        bool hasImmediateIoWork() const;
        bool isComplete();
        void enforceTimeout();
        int getInputFd() const;
        int getOutputFd() const;
        void closeInput();
        void closeOutput();

        void arrangeForNextRequest(
            const http::Request* request,
            const cfg::Location* location
        );

        const std::string &getOutput() const;
        const std::string &getErrorOutput() const;

        // ======== Setters & Getters ========

        void setRequest(const http::Request* request);
        void setLocation(const cfg::Location* location);

    private:
    
        void setupExtensionMap();

        void parseLocationAndRequest();
		void reset();
		bool parsePathInfo();
        void validateScriptPath();

		bool findScriptEnd(
			std::size_t &endPos,
			std::size_t &extensionStartPos
		);
		bool findExecutableScriptEnd(std::size_t &endPos) const;

        void buildEnvVariables();
        void buildArgv();
		void setupScriptPath();

		// ============ Utils of buildEnvVariables() ============
		void addContentEnvVariables();
		void addHeaderEnvVariables();

        // ========= utils of destructor =========
        void closeFd(int& fd);
        void closePipe(int pipeFd[2]);
        void closePipes();
        void freeResources();

        // ============ utils of executor ============

        void createPipes();
        void forkProcess();
        void executeChildProcess();

        // ============ utils of parent process ============

        void validateBodySize(const std::string& body);
        InputWriteResult writeBodyChunk(const std::string& body);
        void setupAsyncParentPipes();
        bool checkProcessExit();
        void validateExitStatus() const;
        void checkTimeout();

};

#endif
