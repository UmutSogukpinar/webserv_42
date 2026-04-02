#ifndef LOCATION_HPP
# define LOCATION_HPP

// ===== Standard includes =====
# include <string>
# include <vector>
# include <stdint.h>

// ===== Custom includes =====
# include "ACommonDirectives.hpp"

namespace cfg
{
    class Server;

    class Location : public ACommonDirectives
    {
    private:

        ConfigValue<std::string> path_;
        ConfigValue<std::string> uploadPath_;
        ConfigValue<std::string> redirectUrl_;

        ConfigValue<std::string> cgiScript_;
        ConfigValue<std::string> cgiPass_;
        std::vector<ConfigValue<std::string> > cgiExtensions_;

        ConfigValue<int>         returnCode_;
		SourceLocation			 srcLoc_;

        std::vector<ConfigValue<std::string> > acceptedMethods_;

        // ========== State flags ==========

        bool uploadEnabled_;
        bool hasRedirectUrl_;
        bool hasReturn_;
        bool hasCgiPass_;
		bool hasCgiScript_;

    public:
        // ========== Constructors / Destructor ==========

        Location();
        Location(
			const ConfigValue<std::string>& path,
			const SourceLocation & srcLoc
		);
        ~Location();

        // Operator overload
        bool operator==(const Location & other) const;

        // =============== Getters ===============

        const ConfigValue<std::string>& getPath() const;
        const ConfigValue<std::string>& getUploadPath() const;
        const ConfigValue<std::string>& getRedirectUrl() const;
        const ConfigValue<std::string>& getCgiPass() const;
        const ConfigValue<std::string>& getCgiScript() const;
        const ConfigValue<int>&         getRedirectCode() const;
        const std::vector<ConfigValue<std::string> >& getAcceptedMethods() const;
        const std::vector<ConfigValue<std::string> >& getCgiExtensions() const;
		const SourceLocation & getSrcLoc() const;
        bool doesHaveReturn() const;
        bool doesHaveCgi() const;
		bool doesNotHaveCgi() const;

        // =============== Setters ===============

        void setPath(const ConfigValue<std::string>& path);
        void setUploadPath(const ConfigValue<std::string>& path);
        void setCgiPass(const ConfigValue<std::string>& pass);
        void setCgiScript(const ConfigValue<std::string>& script);
        void setReturnCode(const ConfigValue<int>& code);
        void setRedirectUrl(const ConfigValue<std::string> & url);
        void setUploadEnabled(bool enabled);
        void setHasReturn(bool doesHaveReturn);
        void setHasCgiPass(bool doesHaveCgiPass);
		void setHasCgiScript(bool doesHaveScript);
        void setHasRedirectUrl(bool doesHaveRedirectUrl);

        // =============== Adders ===============

        void addAcceptedMethod(const ConfigValue<std::string>& method);
        void addCgiExtension(const ConfigValue<std::string>& extension);

        // =============== Setting Defaults ===============

		void setDefaults();

        // =============== Cascading ===============

		void cascade(const Server & server);

        // =============== Validation ===============

        void validate(const SourceLocation & srcLoc) const;

        // =============== Debug ===============

        void debugPrint() const;

    private:

        // =========== Validation utils ===========

		void validateCgi(const SourceLocation & srcLoc) const;
        void validateCgiConfiguration() const;
        void validateMethods() const;
        void validateUploadPath() const;
        void validateReturn() const;
        static bool isValidHttpMethod(const std::string& method);

        // ======== Utils of setDefaults() ========

        void setDefaultAllowedMethods();

        
    };
}

#endif
