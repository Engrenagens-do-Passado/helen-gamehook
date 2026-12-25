#include "BatmanGraphicsPrimitiveCodec.h"
#include <HelenHook/PrimitiveRecordCodec.h>

#include <cmath>
#include <limits>

namespace {
    /** @brief Temporary legacy adapter layout; new script bridge admission will obtain this data from its pack definition. */
    const helen::PrimitiveRecordLayout ArgumentLayout(16, 0, 4, 8, 3, 0);
    /** @brief Temporary legacy pre-cleared return layout, distinct from the engine argument layout. */
    const helen::PrimitiveRecordLayout ResultLayout(16, 0, 1, 4, 3, 0);
}

namespace helen {
    std::optional<std::uint32_t> BatmanGraphicsPrimitiveCodec::ReadUnsigned(
        const void* arguments, unsigned count, unsigned index) noexcept {
        if (arguments == nullptr || index >= count ||
            index > (std::numeric_limits<std::size_t>::max() - 15) / 16) {
            return std::nullopt;
        }

        const auto* record = static_cast<const std::byte*>(arguments) + static_cast<std::size_t>(index) * ArgumentLayout.RecordSize;
        const std::optional<double> numeric = PrimitiveRecordCodec::ReadNumber({record, ArgumentLayout.RecordSize}, ArgumentLayout);
        if (!numeric) {
            return std::nullopt;
        }

        const double value = *numeric;
        if (value < 0.0 ||
            value > static_cast<double>(std::numeric_limits<std::uint32_t>::max()) || std::trunc(value) != value) {
            return std::nullopt;
        }

        return static_cast<std::uint32_t>(value);
    }

    bool BatmanGraphicsPrimitiveCodec::WriteNumber(BatmanGraphicsPrimitiveResult& result, std::uint32_t value) noexcept {
        return PrimitiveRecordCodec::WriteNumber(std::as_writable_bytes(std::span(&result, 1)), ResultLayout, static_cast<double>(value));
    }
}
