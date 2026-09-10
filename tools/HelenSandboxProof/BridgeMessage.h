#pragma once
#include "BridgeOperation.h"
#include <array>
#include <cstddef>
namespace helen::sandbox {
    /** @brief Decoded primitive message; never copied directly to or from the wire. */
    struct BridgeMessage {
        /** @brief Required protocol revision; unsupported revisions fail decoding. */
        std::uint16_t Version;
        /** @brief Fixed operation discriminator, validated independently of native enum representation. */
        BridgeOperation Operation;
        /** @brief Nonzero monotonically increasing identifier within an authenticated session. */
        std::uint64_t RequestId;
        /** @brief Opaque session identity issued by the trusted host. */
        std::array<std::byte,16> SessionId;
        /** @brief Operation-specific bounded scalar, not a pointer or arbitrary payload. */
        std::uint32_t Value;
    };
}
