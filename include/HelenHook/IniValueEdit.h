#pragma once
#include <string>

namespace helen {
/** @brief One immutable prevalidated profile assignment; carries text only, never a path or filesystem authority. */
class IniValueEdit final {
public:
    /** @brief Nonempty printable ASCII section with no bracket, equals, comment or newline injection. */
    const std::wstring Section;
    /** @brief Nonempty printable ASCII key under the exact approved section. */
    const std::wstring Key;
    /** @brief Nonempty bounded printable ASCII value, with no edge whitespace or quoting stripped by profile reads. */
    const std::wstring Value;
    /** @brief Validates profile-representable text before any staging or native mutation can begin. */
    IniValueEdit(std::wstring section, std::wstring key, std::wstring value);
    /** @brief Validates a declared section/key before any value exists, without manufacturing a placeholder assignment. */
    static void ValidateName(const std::wstring& text);
private:
    /** @brief Rejects empty/oversized text, non-ASCII/control characters and ambiguous profile syntax. */
    static void Validate(const std::wstring& text, bool identifier);
};
}
