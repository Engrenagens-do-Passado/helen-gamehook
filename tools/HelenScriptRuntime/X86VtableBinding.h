#pragma once
#include "X86VtableEntry.h"
#include <string_view>
#include <vector>
#include <cstddef>

namespace helen { class JsonValue; }
namespace helen::script {
/** @brief Read-only native object-type check against an approved main-image vtable and selected methods; no method invocation. */
class X86VtableBinding final {
private:
    /** @brief Required main-image-relative address of the expected table. */
    const std::uint32_t Rva;
    /** @brief Bounded unique method slots to verify; no inferred or wildcard entries. */
    const std::vector<X86VtableEntry> Entries;
public:
    /** @brief Parses the exact table/entries schema with at most 16 unique aligned slots. */
    static X86VtableBinding Parse(std::string_view json);
    /** @brief Parses a nested descriptor already bounded by an approved enclosing recipe. */
    static X86VtableBinding Parse(const JsonValue& value);
    /** @brief Checks a required borrowed object's table; caller establishes lifetime and excludes concurrent changes. */
    void Require(const void* object) const;
    /** @brief Copies 4..65536 bytes of ordinary object storage with type checks on source and copied header; caller owns thread/lifetime exclusion. */
    std::vector<std::byte> Capture(void* object, std::size_t byteSize) const;
private:
    /** @brief Retains validated expected layout without accessing memory; x86 only. */
    X86VtableBinding(std::uint32_t rva, std::vector<X86VtableEntry> entries);
    /** @brief Requires the complete range to belong to one main-image region with the exact requested protection. */
    static void RequireImageRange(std::uintptr_t address, std::size_t bytes, void* module, unsigned long protection);
};
}
