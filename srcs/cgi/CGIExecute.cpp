#include <unistd.h>

#include "../../includes/CGIHandler.hpp"
#include "../../includes/utils/utils.hpp"

void CGIHandler::executeScript()
{
    createPipes();

    try
    {
        forkProcess();
        if (cgiPid_ == 0)
            executeChildProcess();

        handleParentProcess();
    }
    catch (...)
    {
        freeResources();
        closePipes();
        throw ;
    }
    
}

void CGIHandler::createPipes()
{
    if (pipe(inputPipe_) == status::FAILURE)
        throw std::runtime_error("failed to create CGI input pipe");

    if (pipe(outputPipe_) == status::FAILURE)
    {
        closePipes();
        throw std::runtime_error("failed to create CGI output pipe");
    }
}

void CGIHandler::forkProcess()
{
    cgiPid_ = fork();

    if (cgiPid_ < 0)
    {
        throw std::runtime_error("failed to fork CGI process");
    }

}

void CGIHandler::executeChildProcess()
{
    if (dup2(inputPipe_[pipe_io::READ_END], STDIN_FILENO) == status::FAILURE)
        std::exit(EXIT_FAILURE);
    if (dup2(outputPipe_[pipe_io::WRITE_END], STDOUT_FILENO) == status::FAILURE)
        std::exit(EXIT_FAILURE);
    if (dup2(outputPipe_[pipe_io::WRITE_END], STDERR_FILENO) == status::FAILURE)
        std::exit(EXIT_FAILURE);

    closePipes();
    execve(argv_[0], argv_, envp_);
    std::exit(EXIT_FAILURE);
}

void CGIHandler::handleParentProcess()
{
    closePipe(&inputPipe_[pipe_io::READ_END]);
    closePipe(&outputPipe_[pipe_io::WRITE_END]);

    writeRequestBodyToCgi(inputPipe_[pipe_io::WRITE_END]);
    closePipe(&inputPipe_[pipe_io::WRITE_END]);

    output_ = readAllFromFd(outputPipe_[pipe_io::READ_END]);
    closePipe(&outputPipe_[pipe_io::READ_END]);

    waitForCgiProcess();
}
