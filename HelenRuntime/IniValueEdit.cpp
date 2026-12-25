#include <HelenHook/IniValueEdit.h>
#include <stdexcept>
#include <utility>

namespace helen {
void IniValueEdit::ValidateName(const std::wstring& text) { Validate(text, true); }
IniValueEdit::IniValueEdit(std::wstring section, std::wstring key, std::wstring value)
    : Section(std::move(section)), Key(std::move(key)), Value(std::move(value)) {
    Validate(Section, true);
    Validate(Key, true);
    Validate(Value, false);
}
void IniValueEdit::Validate(const std::wstring& text, bool identifier) {
    if (text.empty() || text.size() > 126 || text.front() == L' ' || text.back() == L' ') {
        throw std::invalid_argument("INI edit requires bounded nonempty text without edge whitespace");
    }
    for (wchar_t character : text) {
        if (character < 32 || character > 126 ||
            (identifier && (character == L'[' || character == L']' || character == L'=' || character == L';'))) {
            throw std::invalid_argument("INI edit contains unsupported profile syntax or non-ASCII characters");
        }
    }
    if (!identifier && (text.front() == L'\"' || text.front() == L'\'' || text.back() == L'\"' || text.back() == L'\'')) {
        throw std::invalid_argument("INI edit cannot rely on profile quote stripping");
    }
}
}
