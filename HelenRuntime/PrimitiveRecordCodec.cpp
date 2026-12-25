#include <HelenHook/PrimitiveRecordCodec.h>
#include <bit>
#include <cmath>
#include <cstring>

namespace helen {
static_assert(std::endian::native == std::endian::little);
std::uint32_t PrimitiveRecordCodec::ReadTag(std::span<const std::byte> record, const PrimitiveRecordLayout& layout) noexcept {
    std::uint32_t tag = 0;
    std::memcpy(&tag, record.data() + layout.TagOffset, layout.TagWidth);
    return tag;
}
std::optional<double> PrimitiveRecordCodec::ReadNumber(std::span<const std::byte> record, const PrimitiveRecordLayout& layout) noexcept {
    if (record.size() != layout.RecordSize || ReadTag(record, layout) != layout.NumberTag) { return std::nullopt; }
    double value;
    std::memcpy(&value, record.data() + layout.NumberOffset, sizeof(value));
    if (!std::isfinite(value)) { return std::nullopt; }
    return value;
}
bool PrimitiveRecordCodec::WriteNumber(std::span<std::byte> record, const PrimitiveRecordLayout& layout, double value) noexcept {
    if (record.size() != layout.RecordSize || !std::isfinite(value)) { return false; }
    const std::uint32_t tag = ReadTag(record, layout);
    if (tag != layout.UndefinedTag && tag != layout.NumberTag) { return false; }
    std::memcpy(record.data() + layout.NumberOffset, &value, sizeof(value));
    std::memcpy(record.data() + layout.TagOffset, &layout.NumberTag, layout.TagWidth);
    return true;
}
}
