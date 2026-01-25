#include <stdexcept>
#include <sstream>
#include <cstdlib>

#include "../../../includes/config/directives/ListenDirective.hpp"

namespace cfg
{
    // Constructor
    ListenDirective::ListenDirective(
        const std::string& ip,
        uint16_t port,
        bool isDefault
    )
        : ip_(ip.empty() ? "0.0.0.0" : ip),
          port_(port),
          isDefault_(isDefault)
    {}

    // Destructor
    ListenDirective::~ListenDirective() {}


    // * ======= Getters =======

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

    // * ==================== Validation ====================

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
        // IP empty check
        if (ip_.empty())
            throw std::runtime_error("listen: IP address is empty");

        // Port check
        if (port_ == 0)
            throw std::runtime_error("listen: port cannot be 0");

        // IPv4 basic validation
        std::stringstream ss(ip_);
        std::string segment;
        int count = 0;

        while (std::getline(ss, segment, '.'))
        {
            if (segment.empty())
                throw std::runtime_error("listen: invalid IP format");

            char* end;
            long value = std::strtol(segment.c_str(), &end, 10);

            if (*end != '\0' || value < 0 || value > 255)
                throw std::runtime_error("listen: invalid IP format");

            ++count;
        }

        if (count != 4)
            throw std::runtime_error("listen: invalid IP format");
    }

    // * ==================== Helper Methods ====================

    /**
     * @brief Compares two ListenDirective objects by address only.
     *
     * Checks whether both listen directives bind to the same network address,
     * defined as the combination of IP address and port number.
     *
     * @param other (cfg::ListenDirective): The ListenDirective to compare against.
     * 
     * @return (bool): true if both directives use the same IP and port, false otherwise.
     */

    bool ListenDirective::equalsAddress(
        const ListenDirective& other) const
    {
        return (ip_ == other.ip_ && port_ == other.port_);
    }
}
