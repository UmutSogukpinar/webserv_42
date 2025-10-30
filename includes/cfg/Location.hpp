#ifndef LOCATION_HPP
# define LOCATION_HPP

# include <string>
# include <map>
# include <vector>
# include <stdint.h>

namespace cfg
{
    class Location
    {
        private:
            // ======= Attributes =======

            std::map<uint16_t, std::string> errorPages_;
            std::vector<std::string> acceptedMethods_;
            std::vector<std::string> indexes_;
            std::string cgiScript_;
            std::string cgiPass_;
            std::string path_;
            std::string redirectUrl_;
            std::string root_;
            std::string uploadPath_;
            bool autoindex_;
            bool uploadEnabled_;
            bool hasRedirect_;

        public:

            // ======= Constructors & Destructor =======

            Location();
            Location(const std::string& path);
            ~Location();

            // ======= Getters =======
            const std::map<uint16_t, std::string>& getErrorPages() const;
            const std::vector<std::string>& getAcceptedMethods() const;
            const std::vector<std::string>& getIndexes() const;
            const std::string& getPath() const;
            const std::string& getRoot() const;
            const std::string& getUploadPath() const;
            const std::string& getRedirectUrl() const;
            const std::string& getCgiPass() const;
            const std::string& getCgiScript() const;
            bool isAutoindex() const;
            bool hasRedirect() const;
            bool isUploadEnabled() const;

            // ======= Setters =======

            void setPath(const std::string& path);
            void setRoot(const std::string& root);
            void setIndexes(const std::vector<std::string>& indexes);
            void setCgiPass(const std::string& cgiPass);
            void setCgiScript(const std::string& cgiScript);
            void setUploadPath(const std::string& uploadPath);
            void setRedirectUrl(const std::string& redirectUrl);
            void setHasRedirect(bool hasRedirect);
            void setAutoindex(bool autoindex);
            void setUploadEnabled(bool enabled);
            void setIndexes(const std::vector<std::string>& indexes);

            // ======= Adders =======
            void addAcceptedMethod(const std::string& method);
            void addErrorPage(uint16_t code, const std::string& path);
    };
}

#endif
