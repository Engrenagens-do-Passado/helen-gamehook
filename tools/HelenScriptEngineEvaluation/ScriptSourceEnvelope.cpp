#include "ScriptSourceEnvelope.h"
#include "SourceEnvelopeError.h"
#include <windows.h>
#include <algorithm>
#include <stdexcept>

namespace helen::sandbox {
void ScriptSourceEnvelope::ValidateSource(std::string_view source) {
    if (source.empty() || source.size() > MaximumSourceSize || source.find('\0') != std::string_view::npos) {
        throw SourceEnvelopeError("Script source length or NUL violates the envelope contract");
    }
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, source.data(), static_cast<int>(source.size()), nullptr, 0) == 0) {
        throw SourceEnvelopeError("Script source is not valid UTF-8");
    }
}

std::array<std::byte, ScriptSourceEnvelope::WireSize> ScriptSourceEnvelope::Encode(std::string_view source) {
    ValidateSource(source);
    std::array<std::byte, WireSize> wire{};
    wire[0] = std::byte{'H'};
    wire[1] = std::byte{'H'};
    wire[2] = std::byte{'J'};
    wire[3] = std::byte{'S'};
    wire[4] = std::byte{1};
    wire[6] = static_cast<std::byte>(source.size() & 255);
    wire[7] = static_cast<std::byte>(source.size() >> 8);
    for (std::size_t index = 0; index < source.size(); ++index) {
        wire[index + 8] = static_cast<std::byte>(static_cast<unsigned char>(source[index]));
    }
    return wire;
}

std::string ScriptSourceEnvelope::Decode(std::span<const std::byte> wire) {
    if (wire.size() != WireSize) { throw SourceEnvelopeError("Script envelope requires exactly 4096 bytes"); }
    if (wire[0] != std::byte{'H'} || wire[1] != std::byte{'H'} || wire[2] != std::byte{'J'} || wire[3] != std::byte{'S'} ||
        wire[4] != std::byte{1} || wire[5] != std::byte{0}) {
        throw SourceEnvelopeError("Script envelope magic or version mismatch");
    }
    const std::size_t size = std::to_integer<unsigned>(wire[6]) | (std::to_integer<unsigned>(wire[7]) << 8);
    if (size == 0 || size > MaximumSourceSize) { throw SourceEnvelopeError("Script envelope source length exceeds contract"); }
    for (std::size_t index = size + 8; index < wire.size(); ++index) {
        if (wire[index] != std::byte{0}) { throw SourceEnvelopeError("Script envelope padding must be zero"); }
    }
    const std::string source(reinterpret_cast<const char*>(wire.data() + 8), size);
    ValidateSource(source);
    return source;
}
}
