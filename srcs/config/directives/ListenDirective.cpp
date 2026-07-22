// ======= Built-in includes =======
#include <stdexcept>
#include <sstream>
#include <cstdlib>

// ======= Custom includes =======
#include "../../../includes/config/directives/ListenDirective.hpp"
#include "../../../includes/constants/ConfigConstants.hpp"

namespace cfg
{
    // Constructor
    ListenDirective::ListenDirective(
        const std::string& ip,
        uint16_t port,
        bool isDefault
    )
        : ip_(ip.empty() ? config_defaults::IP : ip),
          port_(port),
          isDefault_(isDefault)
    {}

    // Destructor
    ListenDirective::~ListenDirective() {}

    // '==' overload
    bool ListenDirective::operator== (const ListenDirective& other) const
    {
        return (ip_ == other.ip_ && port_ == other.port_);
    }


    // '<' overload
    bool ListenDirective::operator< (const ListenDirective& other) const
    {
        if (ip_ == other.ip_) return (port_ < other.port_);

        return (ip_ < other.ip_);
    }

    // ======= Getters =======

    const std::string& ListenDirective::getIp() const
    {
        return (ip_);
    }


    uint16_t ListenDirective::getPort() const
    {
        return (port_);
    }


    bool ListenDirective::isDefault() const
    {
        return (isDefault_);
    }

    // ==================== Validation ====================

	/**
	 * Validates the `listen` directive configuration.
	 *
	 * Validation rules:
	 * - IP address must not be empty.
	 * - Port number must be non-zero.
	 * - IP address must be a valid IPv4 address in dotted-decimal notation
	 *   (four numeric octets, each in the range 0–255).
	 *
	 * This validation is purely configuration-level and does not perform
	 * any runtime checks such as socket binding or port availability.
	 *
	 * @throws std::runtime_error if the listen configuration is invalid.
	 */
    void ListenDirective::validate() const
    {
        if (ip_.empty()) throw std::runtime_error("listen: IP address is empty");
        if (port_ == 0) throw std::runtime_error("listen: port cannot be 0");

        // ========= IPv4 validation =========
        std::stringstream ss(ip_);
        std::string segment;
        int count = 0;
        const static char DOT = '.';

        while (std::getline(ss, segment, DOT))
        {
            if (segment.empty())
                throw std::runtime_error("listen: invalid IP format");

            char* end;
            long value = strtol(segment.c_str(), &end, 10);

            if (*end != '\0' || value < 0 || value > 255)
                throw std::runtime_error("listen: invalid IP format");

            ++count;
        }

        if (count != 4) throw std::runtime_error("listen: invalid IP format");
    }

}
