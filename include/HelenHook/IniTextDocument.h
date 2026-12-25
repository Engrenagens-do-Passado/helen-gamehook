#pragma once
#include <HelenHook/IniTextEncoding.h>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace helen {
/** @brief Editable INI lines with immutable encoding and original bytes for caller-owned reconciliation. */
class IniTextDocument final {
public:
    /** @brief Lines without CRLF/LF delimiters; UTF-16 input is represented as UTF-8 here, single-byte input stays opaque. */
    std::vector<std::string> Lines;
    /** @brief Required explicit on-disk encoding; editing lines cannot silently change it. */
    const IniTextEncoding Encoding;
    /** @brief Exact bytes captured at decode; empty is also valid for a new document with no prior file snapshot. */
    const std::string RawBytes;
    /** @brief Constructs decoded or new content with an explicit valid encoding, without reading or writing any file. */
    IniTextDocument(std::vector<std::string> lines, IniTextEncoding encoding, std::string rawBytes)
        : Lines(std::move(lines)), Encoding(encoding), RawBytes(std::move(rawBytes)) {
        if (Encoding != IniTextEncoding::SingleByte && Encoding != IniTextEncoding::Utf16LittleEndian) {
            throw std::invalid_argument("Unsupported INI text encoding");
        }
    }
};
}
