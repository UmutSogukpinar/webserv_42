#ifndef LOCATION_HPP
# define LOCATION_HPP

// ========= Includes =========

# include "string"
# include "map"
# include "vector"


// ========= namespace cfg =========

namespace cfg
{

    class Location
    {
        private:
            // ===== Attributes =====

            std::map<std::string, std::string> cgi_;
            std::vector<std::string> acceptedMethods_;
            std::string path_;
            std::string redirectUrl_;
            std::string root_;
            std::string index_;
            std::string uploadPath_;
            int redirectCode_;
            bool autoindex_;
            bool uploadEnabled_;
            bool hasRedirect_;


        public:

            // ========= Constructors & Destructor =========

            Location();
            ~Location();


            // ============= Getters =============

            const std::string& getPath() const;
            const std::string& getRoot() const;
            const std::string& getIndex() const;
            const std::string& getUploadPath() const;
            const std::string& getRedirectUrl() const;
            const std::vector<std::string>& getAcceptedMethods() const;
            const std::map<std::string, std::string>& getCgi() const;
            int  getRedirectCode() const;
            bool isAutoindex() const;
            bool hasRedirect() const;
            bool isUploadEnabled() const;

            // ============ Setters =============

            void setPath(const std::string& path);
            void setRoot(const std::string& root);
            void setIndex(const std::string& index);
            void setUploadPath(const std::string& uploadPath);
            void setRedirectUrl(const std::string& redirectUrl);
            void setRedirectCode(int code);
            void setHasRedirect(bool hasRedirect);
            void setAutoindex(bool autoindex);
            void setUploadEnabled(bool enabled);

            // ============ Adders =============

            void addAcceptedMethod(const std::string& method);
            void addCgi(const std::string& extension, const std::string& path);


            // ============= Methods =============

    };
}



#endif