#ifndef LISTEN_DIRECTIVE_HPP
# define LISTEN_DIRECTIVE_HPP

# include <string>
# include <stdint.h>

namespace cfg
{
    class ListenDirective
    {
        private:
            std::string ip_;
            uint16_t    port_;
            bool        isDefault_;

        public:
            // ========= Constructors =========

            ListenDirective(
                const std::string& ip,
                uint16_t port,
                bool isDefault
            );

            ~ListenDirective();

            // ========= Getters =========

            const std::string& getIp() const;
            uint16_t           getPort() const;
            bool               isDefault() const;

            // ========= Validate =========

            void               validate() const;

            // ========= Helpers =========

            bool equalsAddress(const ListenDirective& other) const;
    };
}

#endif
