#include "ScriptCompletionCodec.h"
#include <algorithm>
#include <stdexcept>
namespace helen::sandbox {
std::array<std::byte, ScriptCompletionCodec::HeaderSize> ScriptCompletionCodec::Header(const std::array<std::byte, 16>& session, std::size_t length) {
    if (session == std::array<std::byte, 16>{} || length > MaximumText) { throw std::invalid_argument("Invalid completion identity or length"); }
    std::array<std::byte, HeaderSize> bytes{};
    bytes[0] = std::byte{'H'}; bytes[1] = std::byte{'H'}; bytes[2] = std::byte{'D'}; bytes[3] = std::byte{'C'};
    bytes[4] = std::byte{1};
    std::copy(session.begin(), session.end(), bytes.begin() + 8);
    for (std::size_t index = 0; index < 4; ++index) { bytes[24 + index] = static_cast<std::byte>((length >> (index * 8)) & 255); }
    return bytes;
}
bool ScriptCompletionCodec::IsHeader(std::span<const std::byte> bytes) {
    return bytes.size() == HeaderSize && bytes[0] == std::byte{'H'} && bytes[1] == std::byte{'H'} &&
        bytes[2] == std::byte{'D'} && bytes[3] == std::byte{'C'};
}
std::size_t ScriptCompletionCodec::ReadHeader(std::span<const std::byte> bytes, const std::array<std::byte, 16>& session) {
    if (!IsHeader(bytes)) { throw std::invalid_argument("Invalid completion header"); }
    std::uint32_t length = 0;
    for (std::size_t index = 0; index < 4; ++index) { length |= std::to_integer<std::uint32_t>(bytes[24 + index]) << (index * 8); }
    const auto expected = Header(session, length);
    if (!std::equal(bytes.begin(), bytes.end(), expected.begin())) { throw std::invalid_argument("Completion session, version or reserved bytes mismatch"); }
    return length;
}
std::array<std::byte, ScriptCompletionCodec::PayloadSize> ScriptCompletionCodec::Payload(std::string_view text) {
    if (text.empty() || text.size() > MaximumText) { throw std::invalid_argument("Diagnostic text length outside bound"); }
    std::array<std::byte, PayloadSize> bytes{};
    for (std::size_t index = 0; index < text.size(); ++index) {
        const unsigned char value = static_cast<unsigned char>(text[index]);
        if (value < 32 || value > 126) { throw std::invalid_argument("Diagnostic text must be printable ASCII"); }
        bytes[index] = static_cast<std::byte>(value);
    }
    return bytes;
}
std::string ScriptCompletionCodec::ReadPayload(std::span<const std::byte> bytes, std::size_t length) {
    if (bytes.size() != PayloadSize || length == 0 || length > MaximumText) { throw std::invalid_argument("Invalid diagnostic payload size"); }
    for (std::size_t index = 0; index < bytes.size(); ++index) {
        const unsigned value = std::to_integer<unsigned>(bytes[index]);
        if (index < length ? (value < 32 || value > 126) : value != 0) { throw std::invalid_argument("Invalid diagnostic text or padding"); }
    }
    return std::string(reinterpret_cast<const char*>(bytes.data()), length);
}
std::string ScriptCompletionCodec::LogRecord(std::string_view text) {
    (void)Payload(text);
    std::string record = "{\"kind\":\"worker-diagnostic\",\"trust\":\"untrusted-worker-data\",\"text\":\"";
    record.reserve(2 * MaximumText + 128);
    for (const char value : text) {
        if (value == '"' || value == '\\') { record += '\\'; }
        record += value;
    }
    return record + "\"}";
}
}
