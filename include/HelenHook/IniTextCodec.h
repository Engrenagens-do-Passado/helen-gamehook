#pragma once
#include <HelenHook/IniTextDocument.h>
#include <optional>
#include <string_view>

namespace helen {
/** @brief Pure INI text mechanisms with exact key matching; owns no files, game settings, transactions or script authority. */
class IniTextCodec final {
public:
    /** @brief Decodes opaque single-byte or BOM-prefixed UTF-16LE content, retaining exact original bytes; malformed UTF-16 fails. */
    static std::optional<IniTextDocument> Decode(std::string bytes);
    /** @brief Encodes edited lines in the original encoding with CRLF separators and no added final newline; invalid UTF-8 for UTF-16 fails. */
    static std::optional<std::string> Encode(const IniTextDocument& document);
    /** @brief Splits LF-delimited text and removes one trailing CR from each line, matching existing normalized INI handling. */
    static std::vector<std::string> SplitLines(const std::string& text);
    /** @brief Reads the first exact case-sensitive section/key assignment, trimming ASCII whitespace and ignoring semicolon comment lines. */
    static std::optional<std::string> ReadValue(const std::vector<std::string>& lines, std::string_view section_name, std::string_view key_name);
    /** @brief Replaces only the first matching assignment; returns false without editing when absent. Caller owns encoded-value validation. */
    static bool UpdateValue(std::vector<std::string>& lines, std::string_view section_name, std::string_view key_name, std::string_view encoded_value);
    /** @brief Updates a matching key or inserts in the last matching section, appending a new section if absent; preserves unrelated lines. */
    static bool UpsertValue(std::vector<std::string>& lines, std::string_view section_name, std::string_view key_name, std::string_view encoded_value);
private:
    /** @brief Trims only space, tab, carriage return and newline; does not normalize non-ASCII content. */
    static std::string TrimAscii(std::string_view text);
    /** @brief Splits the first equals sign into trimmed key/value text and refuses empty keys. */
    static bool SplitAssignment(std::string_view line, std::string& key, std::string& value);
    /** @brief Matches a trimmed bracketed section using exact case-sensitive interior text. */
    static bool IsSection(std::string_view line, std::string_view section_name);
    /** @brief Converts valid UTF-16 to UTF-8, refusing malformed surrogates and lengths unsupported by Windows conversion. */
    static std::optional<std::string> Utf16ToUtf8(const std::wstring& text);
    /** @brief Converts valid UTF-8 to UTF-16 without replacement characters or unchecked length narrowing. */
    static std::optional<std::wstring> Utf8ToUtf16(const std::string& text);
};
}
