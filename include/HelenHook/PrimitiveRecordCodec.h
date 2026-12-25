#pragma once
#include <HelenHook/PrimitiveRecordLayout.h>
#include <optional>
#include <span>

namespace helen {
/** @brief Bounded finite-double conversion for native numeric records, independent of any game or engine layout. */
class PrimitiveRecordCodec final {
public:
    /** @brief Reads only an exact-sized numeric record; wrong tags, truncated buffers and nonfinite values return absence without mutation. */
    static std::optional<double> ReadNumber(std::span<const std::byte> record, const PrimitiveRecordLayout& layout) noexcept;
    /** @brief Writes only finite numbers into exact-sized undefined/numeric records; failure changes no bytes and success preserves opaque fields. */
    static bool WriteNumber(std::span<std::byte> record, const PrimitiveRecordLayout& layout, double value) noexcept;
private:
    /** @brief Reads the validated tag width with memcpy so unaligned native record storage is supported. */
    static std::uint32_t ReadTag(std::span<const std::byte> record, const PrimitiveRecordLayout& layout) noexcept;
};
}
