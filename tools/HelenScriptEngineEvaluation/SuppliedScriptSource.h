#pragma once
#include "ScriptSourceEnvelope.h"
#include <string_view>

namespace helen::sandbox {
/** @brief Decodes bounded canonical Base64 from an explicit trusted proof CLI argument, never from the script bridge. */
class SuppliedScriptSource final {
public:
    /** @brief Validates alphabet, padding, byte budget, UTF-8 and NUL before returning the existing source envelope. */
    static std::array<std::byte, ScriptSourceEnvelope::WireSize> Decode(std::string_view base64);
private:
    /** @brief Maps only the standard Base64 alphabet to six-bit values; padding is handled separately. */
    static unsigned Digit(char symbol);
};
}
