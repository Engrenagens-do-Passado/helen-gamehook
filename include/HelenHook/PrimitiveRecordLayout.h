#pragma once
#include <cstddef>
#include <cstdint>

namespace helen {
/** @brief Validated numeric record description supplied by native pack binding, never by a worker proposal. */
class PrimitiveRecordLayout final {
public:
    /** @brief Exact bounded byte size of one borrowed native record. */
    const std::size_t RecordSize;
    /** @brief Offset of the unsigned primitive tag within the record. */
    const std::size_t TagOffset;
    /** @brief Tag width in bytes, restricted to one, two or four. */
    const std::size_t TagWidth;
    /** @brief Offset of the eight-byte native little-endian double; alignment is not required. */
    const std::size_t NumberOffset;
    /** @brief Exact numeric tag; other tags are never coerced to numbers. */
    const std::uint32_t NumberTag;
    /** @brief Exact empty primitive tag that can be overwritten without releasing a managed value. */
    const std::uint32_t UndefinedTag;
    /** @brief Rejects invalid widths, record sizes above 256, overflowing/out-of-record fields, overlaps and ambiguous/unrepresentable tags. */
    PrimitiveRecordLayout(std::size_t recordSize, std::size_t tagOffset, std::size_t tagWidth,
        std::size_t numberOffset, std::uint32_t numberTag, std::uint32_t undefinedTag);
};
}
