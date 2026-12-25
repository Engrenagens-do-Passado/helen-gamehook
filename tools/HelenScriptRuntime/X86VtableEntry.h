#pragma once
#include <cstdint>

namespace helen::script {
/** @brief One already-validated expected x86 method pointer in a main-image vtable. */
struct X86VtableEntry final {
    /** @brief Unique aligned byte offset from the declared table base. */
    const std::uint32_t Offset;
    /** @brief Expected method address relative to the same approved executable. */
    const std::uint32_t Rva;
};
}
