#ifndef LISTEN_DIRECTIVE_HPP
# define LISTEN_DIRECTIVE_HPP

// ===== Built-in includes =====
# include <string>
# include <stdint.h>

#define IPV4_ANY_ADDRESS "0.0.0.0"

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

            // Destructor
            ~ListenDirective();

            // ========= operator overloading =========

            bool operator==(const ListenDirective& other) const;
            bool operator<(const ListenDirective& other) const;

            // ========= Getters =========

            const std::string& getIp() const;
            uint16_t           getPort() const;
            bool               isDefault() const;

            // ========= Validate =========

            void               validate() const;

    };
}

#endif
