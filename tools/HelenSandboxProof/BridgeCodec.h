#pragma once
#include "BridgeMessage.h"
#include <span>
#include <vector>
namespace helen::sandbox {
    /** @brief Parses the exact bounded little-endian protocol without trusting structure padding. */
    class BridgeCodec {
    public:
        /** @brief Required wire size; no payload allocation is driven by an untrusted length. */
        static constexpr std::size_t WireSize = 40;
        /** @brief Rejects malformed framing and semantics before exposing a decoded message. */
        static BridgeMessage Decode(std::span<const std::byte> wire);
        /** @brief Serializes a validated message using explicit little-endian offsets. */
        static std::vector<std::byte> Encode(const BridgeMessage& message);
    };
}
