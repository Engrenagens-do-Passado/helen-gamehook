#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

namespace helen::sandbox {
/** @brief Frames one source-session terminal observation, never a capability or authoritative process result. */
class ScriptCompletionCodec final {
public:
    /** @brief Header size matches the existing request frame size without sharing its magic or opcode namespace. */
    static constexpr std::size_t HeaderSize = 40;
    /** @brief Exact transport payload size; bytes beyond the declared text must be zero. */
    static constexpr std::size_t PayloadSize = 4096;
    /** @brief Maximum printable ASCII diagnostic length, including the capture record's escaped text. */
    static constexpr std::size_t MaximumText = 3500;
    /** @brief Encodes a nonzero session identity and bounded payload length; zero length declares success. */
    static std::array<std::byte, HeaderSize> Header(const std::array<std::byte, 16>& session, std::size_t length);
    /** @brief Classifies exact-size completion magic only; callers must still perform full validation. */
    static bool IsHeader(std::span<const std::byte> bytes);
    /** @brief Validates framing, session identity and reserved fields, returning the declared diagnostic length. */
    static std::size_t ReadHeader(std::span<const std::byte> bytes, const std::array<std::byte, 16>& session);
    /** @brief Encodes a nonempty bounded printable ASCII diagnostic with canonical zero padding. */
    static std::array<std::byte, PayloadSize> Payload(std::string_view text);
    /** @brief Rejects truncated/oversized frames, invalid lengths, controls and nonzero padding before copying text. */
    static std::string ReadPayload(std::span<const std::byte> bytes, std::size_t length);
    /** @brief Escapes diagnostic text inside a host-created untrusted-data JSON record without parsing it as authority. */
    static std::string LogRecord(std::string_view text);
};
}
