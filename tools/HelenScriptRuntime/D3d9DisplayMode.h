#pragma once
#include <stdexcept>

namespace helen::script {
/** @brief Positive driver-reported resolution pair, without engine-specific names or refresh-rate selection policy. */
class D3d9DisplayMode final {
public:
    /** @brief Positive horizontal pixel count representable by the native settings domain. */
    const int Width;
    /** @brief Positive vertical pixel count representable by the native settings domain. */
    const int Height;
    /** @brief Rejects invalid dimensions instead of inventing a usable display mode. */
    D3d9DisplayMode(int width, int height) : Width(width), Height(height) {
        if (width <= 0 || height <= 0) { throw std::invalid_argument("Display mode requires positive dimensions"); }
    }
    /** @brief Compares exact dimensions so refresh-rate duplicates can share one menu resolution. */
    bool operator==(const D3d9DisplayMode&) const = default;
};
}
