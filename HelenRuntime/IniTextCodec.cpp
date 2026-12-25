#include <HelenHook/IniTextCodec.h>
#include <windows.h>
#include <cstring>
#include <limits>
#include <sstream>

namespace helen {
/**
 * @brief Removes ASCII leading and trailing whitespace from one string view.
 * @param text Text view that should be trimmed.
 * @return Trimmed text as an owning string.
 */
std::string IniTextCodec::TrimAscii(std::string_view text) {
    std::size_t start = 0;
    while (start < text.size()) {
        const char character = text[start];
        if (character != ' ' && character != '\t' && character != '\r' && character != '\n') {
            break;
        }

        ++start;
    }

    std::size_t end = text.size();
    while (end > start) {
        const char character = text[end - 1];
        if (character != ' ' && character != '\t' && character != '\r' && character != '\n') {
            break;
        }

        --end;
    }

    return std::string(text.substr(start, end - start));
}

/**
 * @brief Splits one INI assignment line into key and value components.
 * @param line Raw INI line that may contain one `key=value` assignment.
 * @param key Receives the trimmed assignment key on success.
 * @param value Receives the trimmed assignment value on success.
 * @return True when the line contains one assignment; otherwise false.
 */
bool IniTextCodec::SplitAssignment(std::string_view line, std::string& key, std::string& value) {
    const std::size_t separator_index = line.find('=');
    if (separator_index == std::string_view::npos) {
        return false;
    }

    key = TrimAscii(line.substr(0, separator_index));
    value = TrimAscii(line.substr(separator_index + 1));
    return !key.empty();
}

/**
 * @brief Returns true when one INI line declares the supplied section.
 * @param line Raw INI line that may contain one section declaration.
 * @param section_name Exact section name that should be matched.
 * @return True when the line declares the supplied section; otherwise false.
 */
bool IniTextCodec::IsSection(std::string_view line, std::string_view section_name) {
    const std::string trimmed = TrimAscii(line);
    if (trimmed.size() < 3 || trimmed.front() != '[' || trimmed.back() != ']') {
        return false;
    }

    return trimmed.substr(1, trimmed.size() - 2) == section_name;
}

/**
 * @brief Splits decoded UTF-8 INI text into normalized lines.
 * @param text Decoded text whose CRLF or LF delimiters should be consumed.
 * @return Lines without trailing carriage-return characters.
 */
std::vector<std::string> IniTextCodec::SplitLines(const std::string& text) {
    std::istringstream stream(text);
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        lines.push_back(line);
    }

    return lines;
}

/**
 * @brief Converts one UTF-16 string into UTF-8 without replacing malformed input.
 * @param text UTF-16 text that should be converted.
 * @return UTF-8 text when conversion succeeds; otherwise no value.
 */
std::optional<std::string> IniTextCodec::Utf16ToUtf8(const std::wstring& text) {
    if (text.empty()) {
        return std::string();
    }

    if (text.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        return std::nullopt;
    }

    const int text_length = static_cast<int>(text.size());
    const int required_length = WideCharToMultiByte(
        CP_UTF8,
        WC_ERR_INVALID_CHARS,
        text.data(),
        text_length,
        nullptr,
        0,
        nullptr,
        nullptr);
    if (required_length <= 0) {
        return std::nullopt;
    }

    std::string converted(static_cast<std::size_t>(required_length), '\0');
    const int actual_length = WideCharToMultiByte(
        CP_UTF8,
        WC_ERR_INVALID_CHARS,
        text.data(),
        text_length,
        converted.data(),
        required_length,
        nullptr,
        nullptr);
    if (actual_length != required_length) {
        return std::nullopt;
    }

    return converted;
}

/**
 * @brief Converts one UTF-8 string into UTF-16 without replacing malformed input.
 * @param text UTF-8 text that should be converted.
 * @return UTF-16 text when conversion succeeds; otherwise no value.
 */
std::optional<std::wstring> IniTextCodec::Utf8ToUtf16(const std::string& text) {
    if (text.empty()) {
        return std::wstring();
    }

    if (text.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        return std::nullopt;
    }

    const int text_length = static_cast<int>(text.size());
    const int required_length = MultiByteToWideChar(
        CP_UTF8,
        MB_ERR_INVALID_CHARS,
        text.data(),
        text_length,
        nullptr,
        0);
    if (required_length <= 0) {
        return std::nullopt;
    }

    std::wstring converted(static_cast<std::size_t>(required_length), L'\0');
    const int actual_length = MultiByteToWideChar(
        CP_UTF8,
        MB_ERR_INVALID_CHARS,
        text.data(),
        text_length,
        converted.data(),
        required_length);
    if (actual_length != required_length) {
        return std::nullopt;
    }

    return converted;
}

/**
 * @brief Encodes one decoded INI document using its original text encoding and CRLF line endings.
 * @param document Decoded lines and required on-disk encoding.
 * @return Complete encoded bytes ready for closed-file publication, or no value when UTF-8 conversion fails.
 */
std::optional<std::string> IniTextCodec::Encode(const IniTextDocument& document) {
    std::string text;
    for (std::size_t index = 0; index < document.Lines.size(); ++index) {
        text += document.Lines[index];
        if (index + 1 < document.Lines.size()) {
            text += "\r\n";
        }
    }

    if (document.Encoding == IniTextEncoding::SingleByte) {
        return text;
    }

    const std::optional<std::wstring> wide_text = Utf8ToUtf16(text);
    if (!wide_text.has_value()) {
        return std::nullopt;
    }

    const unsigned char byte_order_mark[] = { 0xFF, 0xFE };
    std::string encoded_bytes(reinterpret_cast<const char*>(byte_order_mark), sizeof(byte_order_mark));
    encoded_bytes.append(
        reinterpret_cast<const char*>(wide_text->data()),
        wide_text->size() * sizeof(wchar_t));
    return encoded_bytes;
}

/**
 * @brief Reads one required INI value from a specific section.
 * @param lines Loaded INI file lines that should be searched.
 * @param section_name Exact section name that owns the required value.
 * @param key_name Exact key name that should be resolved within the section.
 * @return Trimmed INI value when found; otherwise no value.
 */
std::optional<std::string> IniTextCodec::ReadValue(
    const std::vector<std::string>& lines,
    std::string_view section_name,
    std::string_view key_name) {
    bool in_target_section = false;
    for (const std::string& line : lines) {
        const std::string trimmed = TrimAscii(line);
        if (trimmed.empty() || trimmed[0] == ';') {
            continue;
        }

        if (trimmed.front() == '[') {
            in_target_section = IsSection(trimmed, section_name);
            continue;
        }

        if (!in_target_section) {
            continue;
        }

        std::string key;
        std::string value;
        if (!SplitAssignment(trimmed, key, value)) {
            continue;
        }

        if (key == key_name) {
            return value;
        }
    }

    return std::nullopt;
}

/**
 * @brief Updates one required INI value inside a specific section.
 * @param lines Loaded INI file lines that should be updated in place.
 * @param section_name Exact section name that owns the target value.
 * @param key_name Exact key name that should be updated.
 * @param encoded_value Replacement value text that should be written.
 * @return True when the target key is found and replaced; otherwise false.
 */
bool IniTextCodec::UpdateValue(
    std::vector<std::string>& lines,
    std::string_view section_name,
    std::string_view key_name,
    std::string_view encoded_value) {
    bool in_target_section = false;
    for (std::string& line : lines) {
        const std::string trimmed = TrimAscii(line);
        if (trimmed.empty() || trimmed[0] == ';') {
            continue;
        }

        if (trimmed.front() == '[') {
            in_target_section = IsSection(trimmed, section_name);
            continue;
        }

        if (!in_target_section) {
            continue;
        }

        std::string key;
        std::string value;
        if (!SplitAssignment(trimmed, key, value)) {
            continue;
        }

        if (key == key_name) {
            line = std::string(key_name) + "=" + std::string(encoded_value);
            return true;
        }
    }

    return false;
}

/**
 * @brief Ensures one INI assignment exists by updating it when present or appending it when missing.
 * @param lines Loaded INI file lines that should be updated in place.
 * @param section_name Exact section name that owns the target value.
 * @param key_name Exact key name that should be updated or inserted.
 * @param encoded_value Replacement value text that should be written.
 * @return True when the section exists and is updated, or when a new section/key is appended.
 */
bool IniTextCodec::UpsertValue(
    std::vector<std::string>& lines,
    std::string_view section_name,
    std::string_view key_name,
    std::string_view encoded_value) {
    if (UpdateValue(lines, section_name, key_name, encoded_value)) {
        return true;
    }

    const std::string section_header = std::string("[") + std::string(section_name) + "]";
    bool in_target_section = false;
    bool section_found = false;
    std::size_t insert_index = lines.size();

    for (std::size_t index = 0; index < lines.size(); ++index) {
        const std::string trimmed = TrimAscii(lines[index]);
        if (trimmed.empty() || trimmed[0] == ';') {
            continue;
        }

        if (trimmed.front() == '[') {
            if (in_target_section) {
                insert_index = index;
                in_target_section = false;
            }

            if (IsSection(trimmed, section_name)) {
                section_found = true;
                in_target_section = true;
            }

            continue;
        }

        if (!in_target_section) {
            continue;
        }

        std::string key;
        std::string value;
        if (!SplitAssignment(trimmed, key, value)) {
            continue;
        }

        if (key == key_name) {
            lines[index] = std::string(key_name) + "=" + std::string(encoded_value);
            return true;
        }
    }

    if (in_target_section) {
        section_found = true;
        insert_index = lines.size();
    }

    const std::string new_line = std::string(key_name) + "=" + std::string(encoded_value);
    if (section_found) {
        lines.insert(lines.begin() + static_cast<std::ptrdiff_t>(insert_index), new_line);
        return true;
    }

    if (!lines.empty() && !TrimAscii(lines.back()).empty()) {
        lines.push_back("");
    }

    lines.push_back(section_header);
    lines.push_back(new_line);
    return true;
}

std::optional<IniTextDocument> IniTextCodec::Decode(std::string bytes) {
    IniTextEncoding encoding;
    std::string decoded;
    if (bytes.size() >= 2 && static_cast<unsigned char>(bytes[0]) == 0xFF &&
        static_cast<unsigned char>(bytes[1]) == 0xFE) {
        static_assert(sizeof(wchar_t) == 2, "UTF-16LE codec requires Windows code units");
        const std::size_t encodedLength = bytes.size() - 2;
        if (encodedLength % sizeof(wchar_t) != 0) { return std::nullopt; }
        std::wstring wide(encodedLength / sizeof(wchar_t), L'\0');
        std::memcpy(wide.data(), bytes.data() + 2, encodedLength);
        const std::optional<std::string> converted = Utf16ToUtf8(wide);
        if (!converted) { return std::nullopt; }
        decoded = *converted;
        encoding = IniTextEncoding::Utf16LittleEndian;
    } else {
        decoded = bytes;
        encoding = IniTextEncoding::SingleByte;
    }
    return IniTextDocument(SplitLines(decoded), encoding, std::move(bytes));
}
}
