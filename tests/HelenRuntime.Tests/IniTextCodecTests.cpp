#include <HelenHook/IniTextCodec.h>
#include <windows.h>
#include <cstdio>
#include <stdexcept>

namespace {
/** @brief Characterizes shared INI text behavior with game-neutral literal fixtures and actual encoded bytes. */
class IniTextCodecTests final {
public:
    /** @brief Reports the exact parser, edit or encoding invariant violated by a fixture. */
    static void Require(bool condition, const char* message) {
        if (!condition) { throw std::runtime_error(message); }
    }
    /** @brief Builds literal little-endian code units independently of the production Windows UTF converter. */
    static std::string Utf16(std::u16string_view text) {
        std::string bytes("\xff\xfe", 2);
        for (char16_t value : text) {
            bytes.push_back(static_cast<char>(value & 255));
            bytes.push_back(static_cast<char>(value >> 8));
        }
        return bytes;
    }
    /** @brief Catches changed case/comment handling, duplicate-key selection and unintended neighboring edits. */
    static void LookupAndUpdate() {
        std::vector<std::string> lines{";Amount=99", "[Visual]", " Amount = 2 ", "Amount=3", "[Other]", "Amount=9"};
        Require(helen::IniTextCodec::ReadValue(lines, "Visual", "Amount") == "2", "First exact assignment was not selected");
        Require(!helen::IniTextCodec::ReadValue(lines, "visual", "Amount"), "Section matching lost case sensitivity");
        Require(!helen::IniTextCodec::ReadValue(lines, "Visual", "amount"), "Key matching lost case sensitivity");
        Require(helen::IniTextCodec::UpdateValue(lines, "Visual", "Amount", "4"), "Existing assignment not updated");
        Require(lines == std::vector<std::string>({";Amount=99", "[Visual]", "Amount=4", "Amount=3", "[Other]", "Amount=9"}),
            "Update changed unrelated text or a later duplicate");
        const auto before = lines;
        Require(!helen::IniTextCodec::UpdateValue(lines, "Visual", "Missing", "4") && lines == before,
            "Missing-key update modified text");
    }
    /** @brief Catches insertion outside the intended section and loss of unrelated keys/spacing. */
    static void Upsert() {
        std::vector<std::string> lines{"[Visual]", "Quality=2", "[Other]", "Amount=9"};
        Require(helen::IniTextCodec::UpsertValue(lines, "Visual", "Amount", "4"), "Existing-section insertion failed");
        Require(lines == std::vector<std::string>({"[Visual]", "Quality=2", "Amount=4", "[Other]", "Amount=9"}),
            "New assignment entered the wrong section");
        Require(helen::IniTextCodec::UpsertValue(lines, "Audio", "Gain", "1"), "Missing-section insertion failed");
        Require(lines == std::vector<std::string>({"[Visual]", "Quality=2", "Amount=4", "[Other]", "Amount=9", "", "[Audio]", "Gain=1"}),
            "New section formatting or existing text changed");
        Require(helen::IniTextCodec::UpsertValue(lines, "Visual", "Amount", "8") &&
            helen::IniTextCodec::ReadValue(lines, "Visual", "Amount") == "8", "Upsert did not replace an existing assignment");
    }
    /** @brief Catches byte loss, incorrect line normalization and mutation of the retained recovery snapshot. */
    static void SingleByte() {
        const std::string raw = "; note\n[Visual]\r\nAmount=2\nLabel=" + std::string(1, '\xe9') + "\n";
        auto document = helen::IniTextCodec::Decode(raw);
        Require(document.has_value() && document->Encoding == helen::IniTextEncoding::SingleByte && document->RawBytes == raw,
            "Single-byte encoding or recovery bytes lost");
        Require(helen::IniTextCodec::UpdateValue(document->Lines, "Visual", "Amount", "4"), "Decoded document could not be edited");
        Require(helen::IniTextCodec::Encode(*document) == "; note\r\n[Visual]\r\nAmount=4\r\nLabel=" + std::string(1, '\xe9'),
            "Single-byte serialization changed unrelated bytes or newline policy");
        Require(document->RawBytes == raw, "Editing destroyed original recovery bytes");
        const auto empty = helen::IniTextCodec::Decode("");
        Require(empty && empty->Lines.empty() && helen::IniTextCodec::Encode(*empty) == "", "Empty document handling changed");
    }
    /** @brief Catches lost UTF-16 BOM/code points and silent replacement of malformed Unicode. */
    static void Unicode() {
        const std::string raw = Utf16(u"[Visual]\r\nAmount=2\r\nLabel=\u00e9\U0001F600");
        auto document = helen::IniTextCodec::Decode(raw);
        Require(document && document->Encoding == helen::IniTextEncoding::Utf16LittleEndian && document->RawBytes == raw,
            "UTF-16LE input was not recognized");
        Require(helen::IniTextCodec::UpdateValue(document->Lines, "Visual", "Amount", "4"), "UTF-16 document edit failed");
        Require(helen::IniTextCodec::Encode(*document) == Utf16(u"[Visual]\r\nAmount=4\r\nLabel=\u00e9\U0001F600"),
            "Unicode edit lost characters or changed encoding");
        Require(!helen::IniTextCodec::Decode(std::string("\xff\xfe\x41", 3)), "Odd UTF-16 length accepted");
        Require(!helen::IniTextCodec::Decode(std::string("\xff\xfe\x00\xd8", 4)), "Unpaired UTF-16 surrogate accepted");
        document->Lines = {std::string(1, '\xff')};
        Require(!helen::IniTextCodec::Encode(*document), "Invalid UTF-8 silently replaced during UTF-16 output");
        const auto empty = helen::IniTextCodec::Decode(std::string("\xff\xfe", 2));
        Require(empty && helen::IniTextCodec::Encode(*empty) == std::string("\xff\xfe", 2), "Empty UTF-16 BOM lost");
    }
};
}
/** @brief Runs pure text fixtures with crash dialogs disabled; no user files are opened or written. */
int main() {
    SetErrorMode(0x8003);
    try {
        IniTextCodecTests::LookupAndUpdate();
        IniTextCodecTests::Upsert();
        IniTextCodecTests::SingleByte();
        IniTextCodecTests::Unicode();
        std::puts("{\"suite\":\"IniTextCodec\",\"outcome\":\"Pass\"}");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "INI_TEXT_FAILURE: %s\n", error.what());
        return 1;
    }
}
