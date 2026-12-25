#pragma once
#include "LiveControlKind.h"
#include "LiveEventCodec.h"

namespace helen::script {
/** @brief Canonical lifecycle framing sharing numeric-message size, but never numeric-message authority or interpretation. */
class LiveControlCodec final {
public:
    /** @brief Encodes an exact lifecycle kind with its permitted sequence/detail domain and nonzero session. */
    static std::array<std::byte,LiveEventCodec::WireSize> Encode(const std::array<std::byte,16>& session,
        std::uint64_t sequence, LiveControlKind kind, std::uint32_t detail);
    /** @brief Requires the caller's exact expected identity/kind/sequence and returns only a validated detail. */
    static std::uint32_t Decode(std::span<const std::byte> wire, const std::array<std::byte,16>& session,
        std::uint64_t sequence, LiveControlKind kind);
    /** @brief Classifies exact size and magic only; callers must Decode before using any received field. */
    static bool IsControl(std::span<const std::byte> wire) noexcept;
};
}
