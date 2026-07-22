#ifndef UPLOAD_HANDLER_HPP
# define UPLOAD_HANDLER_HPP

# include <stdexcept>
# include <string>

class UploadHandler
{
    public:
        enum UploadErrorCode
        {
            UPLOAD_FORBIDDEN,
            UPLOAD_CONFLICT,
            UPLOAD_INTERNAL
        };

        class UploadException : public std::runtime_error
        {
            private:
                UploadErrorCode code_;

            public:
                UploadException(
                    UploadErrorCode code,
                    const std::string& message
                );
                UploadErrorCode getCode() const;
        };

        enum PutResult
        {
            PUT_CREATED,
            PUT_REPLACED
        };

        enum PutErrorCode
        {
            PUT_FORBIDDEN,
            PUT_CONFLICT,
            PUT_INTERNAL
        };

        class PutException : public std::runtime_error
        {
            private:
                PutErrorCode code_;

            public:
                PutException(PutErrorCode code, const std::string& message);
                PutErrorCode getCode() const;
        };

        // ========== Public Static Methods ==========
        static std::string handleUpload(
            const std::string& content,
            const std::string& uploadDirectory,
            const std::string& contentType
        );

        static PutResult handlePut(
            const std::string& content,
            const std::string& fullPath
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
