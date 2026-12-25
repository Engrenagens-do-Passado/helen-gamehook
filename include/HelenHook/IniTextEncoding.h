#pragma once

namespace helen {
/** @brief Explicit encoding supported by the shared INI text codec; no ambient code-page conversion is performed. */
enum class IniTextEncoding {
    /** @brief Opaque single-byte input is preserved byte-for-byte within each decoded line. */
    SingleByte,
    /** @brief BOM-prefixed UTF-16LE is strictly decoded to UTF-8 lines and encoded back with its BOM. */
    Utf16LittleEndian
};
}
