#pragma once
#include <system_error>
namespace helen::sandbox::tests {
    /** @brief Distinguishes unavailable Winsock initialization from a measured connection denial. */
    class WinsockSetupFailure : public std::system_error {
    public:
        /** @brief Retains the exact WSAStartup code without labelling it a network access denial. */
        explicit WinsockSetupFailure(int error) : std::system_error(error,std::system_category(),"Winsock setup") {}
    };
}
