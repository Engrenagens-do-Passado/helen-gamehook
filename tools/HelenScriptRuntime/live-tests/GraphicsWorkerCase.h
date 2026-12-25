#pragma once
#include <cstdint>

namespace helen::script::tests {
/** @brief Independent literal expectation for one compiled graphics callback exchange. */
class GraphicsWorkerCase final {
public:
    /** @brief Direct field changed in the normalized draft; the no-op case assigns its existing value. */
    const std::uint32_t Field;
    /** @brief Normalized menu value submitted to the actual worker. */
    const double MenuValue;
    /** @brief Independently expected encoded native value in the returned complete state. */
    const double NativeValue;
    /** @brief Exact expected changed-field mask, including derived detail when appropriate. */
    const double Mask;
    /** @brief Exact expected derived detail-mode result. */
    const double DetailMode;
    /** @brief Independently supplied actual engine detail baseline, which may differ from inferred effect state. */
    const double BaselineDetailMode;
    /** @brief Retains test literals without consulting the script implementation or native field artifact. */
    GraphicsWorkerCase(std::uint32_t field, double menuValue, double nativeValue, double mask, double detailMode, double baselineDetailMode)
        : Field(field), MenuValue(menuValue), NativeValue(nativeValue), Mask(mask), DetailMode(detailMode), BaselineDetailMode(baselineDetailMode) {}
};
}
