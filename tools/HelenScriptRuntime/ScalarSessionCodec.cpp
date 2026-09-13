#include "ScalarSessionCodec.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace helen::script {
std::array<std::byte, ScalarSessionCodec::WireSize> ScalarSessionCodec::Encode(const std::array<std::byte, 16>& session, double value, bool result) {
    static_assert(sizeof(double) == 8 && std::numeric_limits<double>::is_iec559);
    if (session == std::array<std::byte, 16>{} || !std::isfinite(value)) {
        throw std::invalid_argument("Scalar frame requires a nonzero session and finite value");
    }
    std::array<std::byte, WireSize> wire{};
    wire[0] = std::byte{'H'};
    wire[1] = std::byte{'H'};
    wire[2] = std::byte{'S'};
    wire[3] = std::byte{'C'};
    wire[4] = std::byte{1};
    wire[5] = result ? std::byte{2} : std::byte{1};
    std::copy(session.begin(), session.end(), wire.begin() + 8);
    const std::uint64_t bits = std::bit_cast<std::uint64_t>(value);
    for (std::size_t index = 0; index < 8; ++index) {
        wire[24 + index] = static_cast<std::byte>((bits >> (8 * index)) & 255);
    }
    return wire;
}
double ScalarSessionCodec::Decode(std::span<const std::byte> wire, const std::array<std::byte, 16>& session, bool result) {
    if (wire.size() != WireSize) { throw std::invalid_argument("Scalar frame has the wrong size"); }
    std::uint64_t bits = 0;
    for (std::size_t index = 0; index < 8; ++index) {
        bits |= static_cast<std::uint64_t>(std::to_integer<unsigned char>(wire[24 + index])) << (8 * index);
    }
    const double value = std::bit_cast<double>(bits);
    const std::array<std::byte, WireSize> canonical = Encode(session, value, result);
    if (!std::equal(canonical.begin(), canonical.end(), wire.begin())) {
        throw std::invalid_argument("Scalar frame has invalid framing, session, direction or padding");
    }
    return value;
}
}
