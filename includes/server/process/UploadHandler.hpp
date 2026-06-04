#ifndef UPLOAD_HANDLER_HPP
# define UPLOAD_HANDLER_HPP

# include <string>

class UploadHandler
{
    public:
        // ========== Public Static Methods ==========
        static std::string handleUpload(
            const std::string& content,
            const std::string& uploadDirectory,
            const std::string& contentType
        );

    private:
        // ========== Constructors & Destructor ==========
        UploadHandler();
        ~UploadHandler();

        // ========== Private Static Methods ==========
        static std::string generateFileName(
            const std::string& contentType
        );

        static std::string buildFullPath(
            const std::string& uploadDirectory,
            const std::string& fileName
        );

        static void validateUploadDirectory(
            const std::string& uploadDirectory
        );

        static void validateFileName(
            const std::string& fileName
        );

        static void saveUploadedFile(
            const std::string& fullPath,
            const std::string& content
        );

        static bool hasPathTraversal(
            const std::string& fileName
        );

        static std::string extensionFromContentType(
            const std::string& contentType
        );

};

#endif