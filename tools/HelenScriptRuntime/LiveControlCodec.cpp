#include "LiveControlCodec.h"
#include <algorithm>
#include <stdexcept>

namespace helen::script {
std::array<std::byte,LiveEventCodec::WireSize> LiveControlCodec::Encode(const std::array<std::byte,16>& session,
    std::uint64_t sequence, LiveControlKind kind, std::uint32_t detail) {
    if (session == std::array<std::byte,16>{}) { throw std::invalid_argument("Live control session cannot be zero"); }
    if (kind == LiveControlKind::Source) {
        if (sequence != 0 || detail == 0 || detail > 65536) { throw std::invalid_argument("Invalid live source control"); }
    } else if (kind == LiveControlKind::Ready) {
        if (sequence != 0 || detail != 0) { throw std::invalid_argument("Invalid live ready control"); }
    } else if (kind == LiveControlKind::Close || kind == LiveControlKind::Closed) {
        if (detail != 0) { throw std::invalid_argument("Invalid live close control"); }
    } else if (kind == LiveControlKind::Failed) {
        if (detail == 0 || detail > 3500) { throw std::invalid_argument("Invalid live failure length"); }
    } else {
        throw std::invalid_argument("Unknown live control kind");
    }
    std::array<std::byte,LiveEventCodec::WireSize> wire{};
    wire[0] = std::byte{'H'}; wire[1] = std::byte{'H'}; wire[2] = std::byte{'L'}; wire[3] = std::byte{'C'};
    wire[4] = std::byte{1}; wire[5] = static_cast<std::byte>(kind);
    std::copy(session.begin(), session.end(), wire.begin() + 8);
    for (std::size_t index = 0; index < 8; ++index) { wire[24 + index] = static_cast<std::byte>((sequence >> (index * 8)) & 255); }
    for (std::size_t index = 0; index < 4; ++index) { wire[32 + index] = static_cast<std::byte>((detail >> (index * 8)) & 255); }
    return wire;
}
std::uint32_t LiveControlCodec::Decode(std::span<const std::byte> wire, const std::array<std::byte,16>& session,
    std::uint64_t sequence, LiveControlKind kind) {
    if (!IsControl(wire)) { throw std::invalid_argument("Invalid live control size or magic"); }
    std::uint32_t detail = 0;
    for (std::size_t index = 0; index < 4; ++index) { detail |= std::to_integer<std::uint32_t>(wire[32 + index]) << (index * 8); }
    const auto canonical = Encode(session, sequence, kind, detail);
    if (!std::equal(canonical.begin(), canonical.end(), wire.begin())) {
        throw std::invalid_argument("Live control identity, sequence, kind or padding mismatch");
    }
    return detail;
}
bool LiveControlCodec::IsControl(std::span<const std::byte> wire) noexcept {
    return wire.size() == LiveEventCodec::WireSize && wire[0] == std::byte{'H'} && wire[1] == std::byte{'H'} &&
        wire[2] == std::byte{'L'} && wire[3] == std::byte{'C'};
}
}
