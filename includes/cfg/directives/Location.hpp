#ifndef LOCATION_HPP
# define LOCATION_HPP

// ========= Includes =========

# include <string>
# include <map>
# include <vector>
# include <stdint.h>

# include "ADirectiveBlock.hpp"

namespace cfg
{
    class Location : public ADirectiveBlocks
    {
        private:

            // ======= Attributes =======

            std::vector<std::string> acceptedMethods_;
            std::string cgiScript_;
            std::string cgiPass_;
            std::string path_;
            std::string redirectUrl_;
            std::string uploadPath_;
			int	redirectCode_;
            bool hasRedirect_;
            bool autoindex_;
            bool uploadEnabled_;

        public:

            // ======= Constructors & Destructor =======

            Location();
            Location(const std::string& path);
            ~Location();

            // ======= Getters =======

            const std::vector<std::string>& getAcceptedMethods() const;
            const std::string& getPath() const;
            const std::string& getUploadPath() const;
            const std::string& getRedirectUrl() const;
            const std::string& getCgiPass() const;
            const std::string& getCgiScript() const;
			int getRedirectCode() const;
            bool isAutoindex() const;
            bool hasRedirect() const;
            bool isUploadEnabled() const;

            // ======= Setters =======

            void setPath(const std::string& path);
            void setCgiPass(const std::string& cgiPass);
            void setCgiScript(const std::string& cgiScript);
            void setUploadPath(const std::string& uploadPath);
            void setRedirectUrl(const std::string& redirectUrl);
            void setHasRedirect(bool hasRedirect);
			void setRedirectCode(int code);
            void setAutoindex(bool autoindex);
            void setUploadEnabled(bool enabled);

            // ======= Adders =======

            void addAcceptedMethod(const std::string& method);

            // ============= Debug =============
    
            void debugPrint() const;
    };
}

#endif
