#include "LiveEventCodec.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace helen::script {
void LiveEventCodec::WriteUnsigned(std::span<std::byte> wire, std::size_t offset, std::uint64_t value, std::size_t width) {
    for (std::size_t index = 0; index < width; ++index) {
        wire[offset + index] = static_cast<std::byte>((value >> (index * 8)) & 255);
    }
}

std::uint64_t LiveEventCodec::ReadUnsigned(std::span<const std::byte> wire, std::size_t offset, std::size_t width) {
    std::uint64_t value = 0;
    for (std::size_t index = 0; index < width; ++index) {
        value |= static_cast<std::uint64_t>(std::to_integer<unsigned char>(wire[offset + index])) << (index * 8);
    }
    return value;
}

std::array<std::byte, LiveEventCodec::WireSize> LiveEventCodec::Encode(const std::array<std::byte,16>& session,
    std::uint64_t sequence, std::uint32_t eventId, std::span<const double> values, bool result) {
    static_assert(sizeof(double) == 8 && std::numeric_limits<double>::is_iec559);
    if (session == std::array<std::byte,16>{} || sequence == 0 || eventId == 0 || values.size() > MaximumValues) {
        throw std::invalid_argument("Live frame requires nonzero identities and at most sixty-four values");
    }
    std::array<std::byte, WireSize> wire{};
    wire[0] = std::byte{'H'}; wire[1] = std::byte{'H'}; wire[2] = std::byte{'L'}; wire[3] = std::byte{'V'};
    wire[4] = std::byte{1}; wire[5] = result ? std::byte{2} : std::byte{1};
    std::copy(session.begin(), session.end(), wire.begin() + 8);
    WriteUnsigned(wire, 24, sequence, 8);
    WriteUnsigned(wire, 32, eventId, 4);
    WriteUnsigned(wire, 36, values.size(), 2);
    for (std::size_t index = 0; index < values.size(); ++index) {
        if (!std::isfinite(values[index])) { throw std::invalid_argument("Live frame values must be finite"); }
        WriteUnsigned(wire, 40 + index * 8, std::bit_cast<std::uint64_t>(values[index]), 8);
    }
    return wire;
}

std::vector<double> LiveEventCodec::Decode(std::span<const std::byte> wire, const std::array<std::byte,16>& session,
    std::uint64_t sequence, std::uint32_t eventId, bool result) {
    if (wire.size() != WireSize) { throw std::invalid_argument("Live frame has the wrong size"); }
    const std::size_t count = static_cast<std::size_t>(ReadUnsigned(wire, 36, 2));
    if (count > MaximumValues) { throw std::invalid_argument("Live frame count exceeds its bound"); }
    std::vector<double> values;
    values.reserve(count);
    for (std::size_t index = 0; index < count; ++index) {
        values.push_back(std::bit_cast<double>(ReadUnsigned(wire, 40 + index * 8, 8)));
    }
    const auto canonical = Encode(session, sequence, eventId, values, result);
    if (!std::equal(canonical.begin(), canonical.end(), wire.begin())) {
        throw std::invalid_argument("Live frame has invalid identity, direction, version or padding");
    }
    return values;
}
}
