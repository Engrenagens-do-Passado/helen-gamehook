#pragma once
#include <string>
namespace helen { class JsonValue; }
namespace helen::script {
/** @brief Immutable host approval for one existing float32 slot, independently enforced by the native target. */
class LiveScalarGrant final {
public:
    /** @brief Exact slot identifier that must resolve within the requesting pack's owned declarations. */
    const std::string Slot;
    /** @brief Inclusive finite representable lower proposal bound. */
    const double Minimum;
    /** @brief Inclusive finite representable upper proposal bound. */
    const double Maximum;
    /** @brief Requires the exact scalar grant schema and ordered float32-representable bounds. */
    explicit LiveScalarGrant(const JsonValue& value);
};
}
