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


    // ========== Class Methods ==========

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
