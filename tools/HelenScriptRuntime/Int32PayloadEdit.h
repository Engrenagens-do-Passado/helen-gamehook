#pragma once
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
namespace helen::script {
/** @brief Explicit validated integer edit, independent of game-specific field encodings. */
class Int32PayloadEdit final {
public:
    /** @brief Declared field identity resolved by the selected payload layout. */
    const std::uint32_t Field;
    /** @brief Exact signed 32-bit value validated before conversion from numeric protocol data. */
    const std::int32_t Value;
    /** @brief Rejects unknown-width identities, nonfinite/fractional values and signed integer overflow. */
    Int32PayloadEdit(std::uint32_t field, double value) : Field(field), Value(CheckedValue(value)) {
        if (Field >= 64) { throw std::invalid_argument("Integer payload edit identity exceeds its bound"); }
    }
private:
    /** @brief Narrows only after validating the complete numeric domain. */
    static std::int32_t CheckedValue(double value) {
        if (!std::isfinite(value) || std::trunc(value) != value || value < (std::numeric_limits<std::int32_t>::min)() || value > (std::numeric_limits<std::int32_t>::max)()) {
            throw std::invalid_argument("Integer payload edit requires an exact signed 32-bit value");
        }
        return static_cast<std::int32_t>(value);
    }
};
}
