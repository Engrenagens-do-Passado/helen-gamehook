#include "SuppliedScriptSource.h"
#include <stdexcept>
#include <string>

namespace helen::sandbox {
unsigned SuppliedScriptSource::Digit(char symbol) {
    constexpr std::string_view alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    const std::size_t index = alphabet.find(symbol);
    if (index == std::string_view::npos) { throw std::invalid_argument("Source argument contains a non-Base64 character"); }
    return static_cast<unsigned>(index);
}

std::array<std::byte, ScriptSourceEnvelope::WireSize> SuppliedScriptSource::Decode(std::string_view base64) {
    constexpr std::size_t maximumEncodedSize = ((ScriptSourceEnvelope::MaximumSourceSize + 2) / 3) * 4;
    if (base64.empty() || base64.size() > maximumEncodedSize || base64.size() % 4 != 0) {
        throw std::invalid_argument("Source argument length violates the Base64 budget");
    }
    std::size_t padding = 0;
    if (base64.back() == '=') {
        padding = 1;
        if (base64[base64.size() - 2] == '=') { padding = 2; }
    }
    const std::size_t decodedSize = (base64.size() / 4) * 3 - padding;
    if (decodedSize == 0 || decodedSize > ScriptSourceEnvelope::MaximumSourceSize) { throw std::invalid_argument("Decoded source exceeds the envelope budget"); }
    const unsigned last = Digit(base64[base64.size() - padding - 1]);
    if ((padding == 2 && (last & 15) != 0) || (padding == 1 && (last & 3) != 0)) {
        throw std::invalid_argument("Source argument has noncanonical Base64 padding bits");
    }
    std::string source;
    source.reserve(decodedSize);
    for (std::size_t start = 0; start < base64.size(); start += 4) {
        unsigned value = 0;
        for (std::size_t offset = 0; offset < 4; ++offset) {
            const std::size_t index = start + offset;
            value = (value << 6) | (index < base64.size() - padding ? Digit(base64[index]) : 0);
        }
        source.push_back(static_cast<char>((value >> 16) & 255));
        if (source.size() < decodedSize) { source.push_back(static_cast<char>((value >> 8) & 255)); }
        if (source.size() < decodedSize) { source.push_back(static_cast<char>(value & 255)); }
    }
    return ScriptSourceEnvelope::Encode(source);
}
}
