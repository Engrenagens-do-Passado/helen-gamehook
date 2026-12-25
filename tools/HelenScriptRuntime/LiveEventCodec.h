#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace helen::script {
/** @brief Serializes finite numeric event/proposal vectors bound to an exact session, operation and host event. */
class LiveEventCodec final {
public:
    /** @brief Forty header bytes plus sixty-four binary64 values, with zero canonical unused payload bytes. */
    static constexpr std::size_t WireSize = 552;
    /** @brief Maximum input or output vector length; event-specific contracts may impose smaller exact arities. */
    static constexpr std::size_t MaximumValues = 64;
    /** @brief Encodes one event or proposal; rejects zero identities and nonfinite or oversized payloads. */
    static std::array<std::byte, WireSize> Encode(const std::array<std::byte,16>& session,
        std::uint64_t sequence, std::uint32_t eventId, std::span<const double> values, bool result);
    /** @brief Decodes only the exact expected operation and canonical frame; never derives authority from received identifiers. */
    static std::vector<double> Decode(std::span<const std::byte> wire, const std::array<std::byte,16>& session,
        std::uint64_t sequence, std::uint32_t eventId, bool result);
private:
    /** @brief Writes a host-selected field width in little-endian order into validated fixed storage. */
    static void WriteUnsigned(std::span<std::byte> wire, std::size_t offset, std::uint64_t value, std::size_t width);
    /** @brief Reads a fixed host-selected field width after the caller has checked the complete frame size. */
    static std::uint64_t ReadUnsigned(std::span<const std::byte> wire, std::size_t offset, std::size_t width);
};
}
