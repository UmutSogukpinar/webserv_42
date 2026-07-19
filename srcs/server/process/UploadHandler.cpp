#include <ctime>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <sys/stat.h>
#include <unistd.h>

#include "../../../includes/constants/HttpConstants.hpp"
#include "../../../includes/utils/utils.hpp"
#include "../../../includes/server/process/UploadHandler.hpp"

static std::string getParentDirectory(const std::string& path)
{
    const std::string::size_type slash = path.find_last_of('/');

    if (slash == std::string::npos) return (".");
    if (slash == 0) return ("/");
    return (path.substr(0, slash));
}

// ========== Constructors & Destructor ==========

UploadHandler::UploadHandler() {}

UploadHandler::~UploadHandler() {}

// ========== Exceptions ==========

UploadHandler::UploadException::UploadException(
    UploadHandler::UploadErrorCode code,
    const std::string& message
) : std::runtime_error(message), code_(code) {}

UploadHandler::UploadErrorCode UploadHandler::UploadException::getCode() const
{
    return (code_);
}

UploadHandler::PutException::PutException(
    UploadHandler::PutErrorCode code,
    const std::string& message
) : std::runtime_error(message), code_(code) {}

UploadHandler::PutErrorCode UploadHandler::PutException::getCode() const
{
    return (code_);
}

/**
 * @brief Handles the complete upload process.
 *
 * This function validates the upload directory, generates a safe server-side
 * file name, builds the final file path, and saves the uploaded content into
 * that file.
 *
 * @param content The request body content that will be saved.
 * @param uploadDirectory The directory where the uploaded file will be stored.
 * @param contentType The Content-Type header value of the upload request
 *
 *
 * @return The generated uploaded file name.
 *
 * @throws UploadException If validation or file writing fails.
 */
std::string UploadHandler::handleUpload(
    const std::string& content,
    const std::string& uploadDirectory,
    const std::string& contentType
)
{
    std::string fileName;
    std::string fullPath;

    validateUploadDirectory(uploadDirectory);

    fileName = generateFileName(contentType);
    validateFileName(fileName);

    fullPath = buildFullPath(uploadDirectory, fileName);
    try
    {
        saveUploadedFile(fullPath, content);
    }
    catch (const std::exception& e)
    {
        throw UploadException(UPLOAD_FORBIDDEN, e.what());
    }

    return (fileName);
}

/**
 * @brief Handles a PUT body write to a resolved static file path.
 *
 * @param content The request body content that will be saved.
 * @param fullPath The resolved filesystem path to create or replace.
 *
 * @return PUT_CREATED if a new file was written, PUT_REPLACED otherwise.
 *
 * @throws PutException If validation or file writing fails.
 */
UploadHandler::PutResult UploadHandler::handlePut(
    const std::string& content,
    const std::string& fullPath
)
{
    struct stat st;

    if (fullPath.empty())
        throw PutException(PUT_INTERNAL, "PUT target path is empty");

    if (isDirectory(fullPath))
        throw PutException(PUT_FORBIDDEN, "PUT target is a directory");

    const bool existed = isRegularFile(fullPath);
    if (!existed && getPathStat(fullPath, st))
        throw PutException(PUT_FORBIDDEN, "PUT target is not a regular file");

    const std::string parent = getParentDirectory(fullPath);
    if (!isDirectory(parent))
        throw PutException(PUT_CONFLICT, "PUT parent directory does not exist");

    if (!isWritablePath(parent) || (existed && !isWritablePath(fullPath)))
        throw PutException(PUT_FORBIDDEN, "PUT target is not writable");

    try
    {
        saveUploadedFile(fullPath, content);
    }
    catch (const std::exception& e)
    {
        throw PutException(PUT_FORBIDDEN, e.what());
    }

    if (existed) return (PUT_REPLACED);
    return (PUT_CREATED);
}

// ========= Utils of the upload process =========

/**
 * @brief Generates a server-side upload file name.
 *
 * @return A generated file name.
 */
std::string UploadHandler::generateFileName(const std::string& contentType)
{
    const std::string PREFIX = "upload_";
    const std::string UNDERSCORE = "_";
    std::string extension = extensionFromContentType(contentType);
    
    std::ostringstream oss;

    oss << PREFIX
        << std::time(NULL)
        << UNDERSCORE
        << getpid()
        << extension;

    return (oss.str());
}

/**
 * @brief Builds the full file path from the upload directory and file name.
 *
 * @param uploadDirectory The directory where the file will be stored.
 * @param fileName The generated upload file name.
 *
 * @return The full path where the uploaded file will be saved.
 */
std::string UploadHandler::buildFullPath(
    const std::string& uploadDirectory,
    const std::string& fileName
)
{
    const std::string FORWARD_SLASH = "/";

    if (uploadDirectory.empty())
        return (fileName);

    if (uploadDirectory[uploadDirectory.length() - 1] == FORWARD_SLASH[0])
        return (uploadDirectory + fileName);

    return (uploadDirectory + FORWARD_SLASH + fileName);
}

/**
 * @brief Validates the configured upload directory.
 *
 * @param uploadDirectory The directory that should receive uploaded files.
 *
 * @throws UploadException If the directory is empty, does not exist,
 *         is not a directory, or is not writable.
 */
void UploadHandler::validateUploadDirectory(const std::string& uploadDirectory)
{
    struct stat st;

    if (uploadDirectory.empty())
    {
        throw UploadException(UPLOAD_INTERNAL, "Upload directory is empty");
    }

    if (stat(uploadDirectory.c_str(), &st) == -1)
    {
        throw UploadException(
            UPLOAD_CONFLICT,
            "Upload directory does not exist: " + uploadDirectory
        );
    }

    if (!isDirectoryMode(st.st_mode))
    {
        throw UploadException(
            UPLOAD_CONFLICT,
            "Upload path is not a directory: " + uploadDirectory
        );
    }

    if (!isWritablePath(uploadDirectory))
    {
        throw UploadException(
            UPLOAD_FORBIDDEN,
            "Upload directory is not writable: " + uploadDirectory
        );
    }
}

/**
 * @brief Validates a file name before writing it to disk.
 *
 * @param fileName The generated file name.
 *
 * @throws UploadException If the file name is empty or unsafe.
 */
void UploadHandler::validateFileName(const std::string& fileName)
{
    if (fileName.empty())
        throw UploadException(UPLOAD_INTERNAL, "Upload file name is empty");

    if (hasPathTraversal(fileName))
        throw UploadException(
            UPLOAD_INTERNAL,
            "Invalid upload file name: " + fileName
        );
}

/**
 * @brief Saves the uploaded content into the given file path.
 *
 * The content is written in binary mode because uploads may contain images,
 * PDFs, archives, or any other non-text data.
 *
 * @param fullPath The final file path.
 * @param content The request body content that will be saved.
 *
 * @throws std::runtime_error If the file cannot be opened, written, or closed.
 */
void UploadHandler::saveUploadedFile(
    const std::string& fullPath,
    const std::string& content
)
{
    std::ofstream outputFile(fullPath.c_str(), std::ios::out |
                                               std::ios::binary |
                                               std::ios::trunc);

    if (!outputFile.is_open())
        throw std::runtime_error("Failed to open file for writing: " + fullPath);

    outputFile.write(content.c_str(), content.size());

    if (!outputFile.good())
        throw std::runtime_error("Failed to write upload file: " + fullPath);

    outputFile.close();

    if (outputFile.fail())
        throw std::runtime_error("Failed to close upload file: " + fullPath);
}

/**
 * @brief Checks whether a file name contains path traversal patterns.
 *
 * @param fileName The file name to check.
 *
 * @return true if the file name is unsafe, false otherwise.
 */
bool UploadHandler::hasPathTraversal(const std::string& fileName)
{
    const std::string PATH_TRAVERSAL = "..";
    const std::string FORWARD_SLASH = "/";
    const std::string BACKWARD_SLASH = "\\";

    return (
        fileName.find(PATH_TRAVERSAL) != std::string::npos ||
        fileName.find(FORWARD_SLASH) != std::string::npos ||
        fileName.find(BACKWARD_SLASH) != std::string::npos
    );
}

/*
 * @brief Determines the file extension based on its content type.
 *
 * @param contentType The content type of the file.
 *
 * @return The corresponding file extension.
 */
std::string UploadHandler::extensionFromContentType(const std::string& contentType)
{
    static const char EXTENSION_PREFIX = '.';
    static const char DEFAULT_EXTENSION[] = ".bin";

    for (std::size_t i = 0; i < http::mime::TYPE_COUNT; ++i)
    {
        if (contentType == http::mime::TYPES[i].contentType)
        {
            return (
                std::string(1, EXTENSION_PREFIX)
                + http::mime::TYPES[i].extension
            );
        }
    }

    return (DEFAULT_EXTENSION);
}
