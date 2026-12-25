#pragma once
#include <cstdint>
#include <string_view>
#include <vector>

namespace helen { class JsonValue; }
namespace helen::script {
/** @brief Exact-byte main-image entry descriptor; resolves trusted native addresses without invoking or changing code. */
class MainImageCodeBinding final {
public:
    /** @brief Nonzero image-relative location from independently approved pack data. */
    const std::uint32_t Rva;
private:
    /** @brief One to 64 exact expected bytes; no wildcard or relocation repair broadens the match. */
    const std::vector<unsigned char> Expected;
public:
    /** @brief Parses only the bounded rva/expectedBytes schema and rejects unsupported syntax or numeric narrowing. */
    static MainImageCodeBinding Parse(std::string_view json);
    /** @brief Validates an already bounded descriptor nested in an approved native recipe document. */
    static MainImageCodeBinding Parse(const JsonValue& value);
    /** @brief Checks exact read/execute main-image storage at resolution time; callers must exclude concurrent code patching when using the address. */
    std::uintptr_t Resolve() const;
private:
    /** @brief Retains validated immutable descriptor data without reading process memory. */
    MainImageCodeBinding(std::uint32_t rva, std::vector<unsigned char> expected);
    /** @brief Converts one explicit hexadecimal character, refusing whitespace and wildcard syntax. */
    static unsigned char Nibble(char value);
};
}
