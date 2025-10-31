#ifndef A_DIRECTIVE_BLOCK_HPP
# define A_DIRECTIVE_BLOCK_HPP

// ===== Standard includes =====

# include <string>
# include <vector>
# include <map>
# include <stdint.h>

namespace cfg
{
    class ADirectiveBlocks
    {
        protected:

            // ===== Attributes =====

            std::vector<std::string> indexes_;
            std::map<uint16_t, std::string> errorPages_;
            std::string root_;
			bool autoIndex_;


        public:

            // ===== Constructors & Destructor =====

            ADirectiveBlocks() {}
            virtual ~ADirectiveBlocks() {}

            // ===== Getters =====

            const std::vector<std::string>& getIndexes() const;
            const std::map<uint16_t, std::string>& getErrorPages() const;
            const std::string& getRoot() const;
			bool isAutoIndex() const;

            // ===== Setters =====

            void setIndexes(const std::vector<std::string>& files);
            void setRoot(const std::string& root);
			void setAutoIndex(bool autoIndex);

            // ===== Adders =====

            void addErrorPage(uint16_t code, const std::string& path);

            // ===== Debug =====

            virtual void debugPrint() const = 0;
    };

}

#endif