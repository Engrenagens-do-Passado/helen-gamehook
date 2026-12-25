#pragma once
#include "Int32PayloadField.h"
#include "Int32PayloadEdit.h"
#include <span>
#include <string_view>
#include <vector>
namespace helen::script {
/** @brief Bounded immutable layout for copying native integer payloads; performs no process memory or engine access. */
class Int32PayloadLayout final {
private:
    /** @brief Complete nonoverlapping field allowlist in declaration order. */
    const std::vector<Int32PayloadField> Fields;
public:
    /** @brief Required exact captured-buffer size, bounded to 64 KiB. */
    const std::size_t ByteSize;
    /** @brief Parses only the exact byteSize/fields schema, rejecting unknown, duplicated or malformed metadata. */
    static Int32PayloadLayout Parse(std::string_view json);
    /** @brief Reads a declared signed integer from an exact-size captured snapshot, including unaligned fields. */
    std::int32_t Read(std::span<const std::byte> bytes, std::uint32_t field) const;
    /** @brief Validates every edit before constructing a complete copy that preserves all unselected bytes. */
    std::vector<std::byte> Build(std::span<const std::byte> bytes, std::span<const Int32PayloadEdit> edits) const;
    /** @brief Projects an explicit field-ID mask from one to 64 numeric values into a copied payload; rejects missing/readonly selections and invalid selected integers. */
    std::vector<std::byte> BuildSelected(std::span<const std::byte> bytes, std::span<const double> values,
        std::uint64_t selectedMask) const;
    /** @brief Resolves immutable native field metadata and rejects absent identities before runtime capture or mutation. */
    const Int32PayloadField& RequireField(std::uint32_t id) const;
    /** @brief Validates selected numeric expectations then compares exact captured integers, including readonly fields; mismatch throws without modifying bytes. */
    void RequireSelectedValues(std::span<const std::byte> bytes, std::span<const double> values, std::uint64_t selectedMask) const;
private:
    /** @brief Establishes immutable field uniqueness, byte extents and nonoverlap before exposing the layout. */
    Int32PayloadLayout(std::size_t byteSize, std::vector<Int32PayloadField> fields);
    /** @brief Rejects both truncated and oversized buffers before any access or copied modification. */
    void RequireSize(std::span<const std::byte> bytes) const;
};
}
