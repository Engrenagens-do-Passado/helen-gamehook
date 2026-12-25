#pragma once
#include <cstddef>
#include <cstdint>
#include <stdexcept>
namespace helen::script {
/** @brief One pack-declared signed integer field; layout construction separately checks extent and overlap. */
class Int32PayloadField final {
public:
    /** @brief Sparse numeric field identity, bounded to one native 64-bit selection mask. */
    const std::uint32_t Id;
    /** @brief Byte offset within the captured payload, not a process address. */
    const std::size_t Offset;
    /** @brief Whether copied input construction may change this field; reads remain permitted. */
    const bool Writable;
    /** @brief Requires bounded field metadata without inferring write permission or alignment. */
    Int32PayloadField(std::uint32_t id, std::size_t offset, bool writable) : Id(id), Offset(offset), Writable(writable) {
        if (Id >= 64 || Offset > 65532) { throw std::invalid_argument("Integer payload field is outside its metadata bounds"); }
    }
};
}
