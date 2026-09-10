#pragma once
#include "BridgeMessage.h"
namespace helen::sandbox {
    /** @brief Single-owner request authorization state; invalid traffic permanently closes this session. */
    class WorkerSession {
        /** @brief Nonzero identity issued only after authenticating the OS peer. */
        std::array<std::byte,16> Identity;
        /** @brief Last successfully dispatched request, initially no request. */
        std::uint64_t LastRequest=0;
        /** @brief A rejected request prevents subsequent use of the same session. */
        bool Closed=false;
    public:
        /** @brief Requires a nonzero session identity instead of inventing a default. */
        explicit WorkerSession(const std::array<std::byte,16>& identity);
        /** @brief Authorizes one monotonically increasing read-only request on its owning thread. */
        BridgeMessage Execute(const BridgeMessage& request);
    };
}
