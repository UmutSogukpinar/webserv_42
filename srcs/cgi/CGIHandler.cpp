#include <cstring>
#include <unistd.h>
#include <sys/stat.h>

#include "../../includes/config/directives/Location.hpp"
#include "../../includes/cgi/CGIHandler.hpp"
#include "../../includes/cgi/CGIError.hpp"
#include "../../includes/constants/CgiConstants.hpp"
#include "../../includes/http/Request.hpp"
#include "../../includes/utils/utils.hpp"


// ========== Constructors & Destructor ==========

CGIHandler::CGIHandler()
    : request_(NULL),
    location_(NULL),
    argv_(NULL),
    envp_(NULL),
    cgiPid_(fd::INVALID_FD),
    bodyWritten_(0),
    inputClosed_(true),
    outputClosed_(true),
    childExited_(true),
    immediateIoWork_(false),
    childStatus_(0),
    startedAt_(0)
{
    inputPipe_[pipe_io::READ_END] = fd::INVALID_FD;
    inputPipe_[pipe_io::WRITE_END] = fd::INVALID_FD;
    outputPipe_[pipe_io::READ_END] = fd::INVALID_FD;
    outputPipe_[pipe_io::WRITE_END] = fd::INVALID_FD;

    setupExtensionMap();
}

CGIHandler::~CGIHandler()
{
    closePipes();
    freeResources();
}

// ===================== Setup Methods =====================

/**
 * @brief Sets up the map of CGI executables based on file extensions.
 */
void CGIHandler::setupExtensionMap()
{
    cgiExecutables_.clear();
    cgiExecutables_[cgi::extension::PYTHON] = cgi::executable::PYTHON;
    cgiExecutables_[cgi::extension::PHP] = cgi::executable::PHP;
    cgiExecutables_[cgi::extension::JAVASCRIPT] = cgi::executable::JAVASCRIPT;
}

// ====================== Utils to execute cgi ======================

/**
 * @brief Prepares the CGI handler for request execution.
 * 
 * This method resets the internal state of the CGI handler and sets up the
 * necessary information from the provided HTTP request 
 * and location configuration.
 * 
 * @param request   A pointer to the HTTP request that will be processed
 *                  by the CGI handler.
 * @param location  A pointer to the location 
 *                  configuration for the CGI handler.
 * 
 * @throws CGIError if the request or location is null.
 * @throws CGIError if there is an error during the setup process.
 * 
 */
void CGIHandler::arrangeForNextRequest(
    const http::Request* request,
    const cfg::Location* location
)
{
    reset();

    if (!request)
        throw CGIError(
            CGIError::INVALID_REQUEST,
            HTTP_INTERNAL_SERVER_ERROR,
            "CGI request is null"
        );

    if (!location)
        throw CGIError(
            CGIError::INVALID_LOCATION,
            HTTP_INTERNAL_SERVER_ERROR,
            "CGI location is null"
        );
    
    request_ = request;
    location_ = location;

    parseLocationAndRequest();
}

/**
 * @brief Resets the internal state of the CGI handler.
 * 
 * This method closes any open pipes, frees allocated resources, and clears
 * all member variables to prepare the CGI handler for the next request.
**/
void CGIHandler::reset()
{
    closePipes();
    freeResources();

    output_.clear();
    errorOutput_.clear();
    scriptPath_.clear();
    scriptName_.clear();
    scriptExtension_.clear();
    pathInfo_.clear();
    queryString_.clear();
    cookies_.clear();
    cgiPass_.clear();
    root_.clear();
    envVariables_.clear();

    request_ = NULL;
    location_ = NULL;
    cgiPid_ = fd::INVALID_FD;
    bodyWritten_ = 0;
    inputClosed_ = true;
    outputClosed_ = true;
    childExited_ = true;
    childStatus_ = 0;
    startedAt_ = 0;
}

// ============================== Run CGI script ==============================

/**
 * @brief Executes the CGI script based on 
 * the current configuration and request.
 * 
 * @throws  CGIError if there is an error during 
 *          the setup or execution process.
**/
void CGIHandler::run()
{
    startAsync();
}

/**
 * @brief   Builds the argument vector (argv)
 *          for execve based on the script extension.
 * 
 */
void CGIHandler::closeFd(int& fd)
{
    if (fd != fd::INVALID_FD)
    {
        close(fd);
        fd = fd::INVALID_FD;
    }
}

/**
 * @brief Closes both ends of a pipe.
 *
 * This method takes an array representing a pipe (with read and write ends)
 * and closes both file descriptors.
 *
 * @param pipeFd An array of two integers 
 * representing the read and write ends of the pipe.
**/
void CGIHandler::closePipe(int pipeFd[2])
{
    closeFd(pipeFd[pipe_io::READ_END]);
    closeFd(pipeFd[pipe_io::WRITE_END]);
}

/**
 * @brief Closes the input and output pipes used for CGI communication.
**/
void CGIHandler::closePipes()
{
    closePipe(inputPipe_);
    closePipe(outputPipe_);
}

/**
 * @brief Frees the memory allocated for the environment variables.
**/
void CGIHandler::freeResources()
{
    freeArgv(envp_);
    freeArgv(argv_);
    envp_ = NULL;
    argv_ = NULL;
}

// ================== Setters & Getters ==================

/**
 * @brief Sets the request used by this CGI handler.
 *
 * @param request Request pointer to store.
 */
void CGIHandler::setRequest(const http::Request* request)
{
    request_ = request;
}

/**
 * @brief Sets the location configuration used by this CGI handler.
 *
 * @param location Location pointer to store.
 */
void CGIHandler::setLocation(const cfg::Location* location)
{
    location_ = location;
}

/**
 * @brief Returns accumulated CGI standard output.
 *
 * @return CGI output buffer.
 */
const std::string &CGIHandler::getOutput() const
{
    return (output_);
}

/**
 * @brief Returns accumulated CGI standard error.
 *
 * @return CGI error output buffer.
 */
const std::string &CGIHandler::getErrorOutput() const
{
    return (errorOutput_);
}
