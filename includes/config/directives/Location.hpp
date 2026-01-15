#ifndef LOCATION_HPP
# define LOCATION_HPP

# include <string>
# include <vector>
# include <stdint.h>

# include "ADirectiveBlock.hpp"

namespace cfg
{
    class Server;

    class Location : public ADirectiveBlocks
    {
    private:

        ConfigValue<std::string> path_;
        ConfigValue<std::string> uploadPath_;
        ConfigValue<std::string> redirectUrl_;
        ConfigValue<std::string> cgiScript_;
        ConfigValue<std::string> cgiPass_;
        ConfigValue<int>         redirectCode_;
        const Server * const     server_;

        std::vector<ConfigValue<std::string> > acceptedMethods_;

        // ===== State flags =====

        bool hasRedirect_;
        bool uploadEnabled_;
        bool hasReturn_;
        bool hasCgiPass_;

    public:
        // ===== Constructors / Destructor =====

        Location();
        Location(const ConfigValue<std::string>& path, const Server * const server);
        ~Location();

        // ===== Getters =====

        const ConfigValue<std::string>& getPath() const;
        const ConfigValue<std::string>& getUploadPath() const;
        const ConfigValue<std::string>& getRedirectUrl() const;
        const ConfigValue<std::string>& getCgiPass() const;
        const ConfigValue<std::string>& getCgiScript() const;
        const ConfigValue<int>&         getRedirectCode() const;
        const std::vector<ConfigValue<std::string> >& getAcceptedMethods() const;
        bool doesHaveReturn() const;
        bool doesHaveCgi() const;

        // ===== Setters =====

        void setPath(const ConfigValue<std::string>& path);
        void setUploadPath(const ConfigValue<std::string>& path);
        void setRedirectUrl(const ConfigValue<std::string>& url);
        void setCgiPass(const ConfigValue<std::string>& pass);
        void setCgiScript(const ConfigValue<std::string>& script);
        void setRedirectCode(const ConfigValue<int>& code);
        void setUploadEnabled(bool enabled);
        void setHasReturn(bool doesHaveReturn);
        void setHasCgi(bool doesHaveCgi);

        // ===== Adders =====

        void addAcceptedMethod(const ConfigValue<std::string>& method);

        // ===== Validation =====
        void validate() const;

        // ===== Validation =====
		void resolveDirectives(const Server & server);

        // ===== Debug =====

        void debugPrint() const;


    private:

        // ====== Validation utils ======
        void validateMethods() const;
    
    };
}

#endif
