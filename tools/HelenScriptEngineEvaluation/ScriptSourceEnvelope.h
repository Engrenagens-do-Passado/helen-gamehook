#pragma once
#include <array>
#include <cstddef>
#include <span>
#include <string>
#include <string_view>

namespace helen::sandbox {
/** @brief Validates a fixed supervisor-to-worker UTF-8 source message; carries no filesystem or native-call authority. */
class ScriptSourceEnvelope final {
public:
    /** @brief Fixed message length matches the existing transport's maximum owned buffer. */
    static constexpr std::size_t WireSize = 4096;
    /** @brief Eight header bytes leave this many bytes for source, excluding any terminator. */
    static constexpr std::size_t MaximumSourceSize = WireSize - 8;
    /** @brief Encodes nonempty valid UTF-8 without NUL; rejects source beyond the fixed budget. */
    static std::array<std::byte, WireSize> Encode(std::string_view source);
    /** @brief Rejects all malformed headers, lengths, UTF-8, and padding before returning an owned source copy. */
    static std::string Decode(std::span<const std::byte> wire);
private:
    /** @brief Enforces the source byte budget, absence of NUL, and Windows strict UTF-8 validation. */
    static void ValidateSource(std::string_view source);
};
}
