#pragma once
#include <array>
#include <cstdint>
#include <span>

namespace helen::script {
/** @brief Immutable native-owned event/proposal copy; ticket and generation never originate from script data. */
class NativeEventPacket final {
private:
    /** @brief Fixed payload storage excludes allocation and lifetime dependencies on caller buffers. */
    const std::array<double,64> Data;
public:
    /** @brief Nonzero host-selected event identity. */
    const std::uint32_t EventId;
    /** @brief Monotonic native request identity, preserved when a result is published. */
    const std::uint64_t Ticket;
    /** @brief Native context lifetime captured at submission and checked before result delivery. */
    const std::uint64_t Generation;
    /** @brief Number of initialized meaningful payload entries, including valid zero-argument events. */
    const std::uint32_t Count;
    /** @brief Copies finite bounded values and rejects absent native identities. */
    NativeEventPacket(std::uint32_t eventId, std::uint64_t ticket, std::uint64_t generation, std::span<const double> values);
    /** @brief Borrows only meaningful immutable values for this packet's lifetime. */
    std::span<const double> Values() const noexcept;
    /** @brief Bounded nonthrowing validation used before native callback submission allocates any state. */
    static bool IsValid(std::uint32_t eventId, std::span<const double> values) noexcept;
private:
    /** @brief Copies a bounded finite payload into fixed storage, leaving unused entries zeroed. */
    static std::array<double,64> Copy(std::span<const double> values);
};
}
