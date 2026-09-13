#pragma once
#include <array>
#include <cstddef>
#include <span>

namespace helen::script {
/** @brief Frames one finite numeric input or proposal, bound to a unique startup session and direction. */
class ScalarSessionCodec final {
public:
    /** @brief Fixed size supports exact message reads and shares no proof-capability opcode. */
    static constexpr std::size_t WireSize = 40;
    /** @brief Encodes a finite input or result; the boolean is host protocol state, never script-selected authority. */
    static std::array<std::byte, WireSize> Encode(const std::array<std::byte, 16>& session, double value, bool result);
    /** @brief Requires canonical framing, exact live session, expected direction and a finite primitive numeric payload. */
    static double Decode(std::span<const std::byte> wire, const std::array<std::byte, 16>& session, bool result);
};
}
