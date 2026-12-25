#pragma once
#include <cstdint>
#include <string>

namespace helen { class JsonValue; }
namespace helen::script {
/** @brief Independently installed numeric authority for one own-pack persistent setting and one float32 slot; contains no paths or INI keys. */
class LivePersistentScalarGrant final {
public:
    /** @brief Exact persistent-setting declaration ID that native binding must resolve inside the requesting pack. */
    const std::string Setting;
    /** @brief Exact own-pack float32 slot identifier, independently checked against registered storage. */
    const std::string Slot;
    /** @brief Inclusive int32 lower limit for the persistent value. */
    const std::int32_t Minimum;
    /** @brief Inclusive int32 upper limit, never lower than Minimum. */
    const std::int32_t Maximum;
    /** @brief Inclusive finite float32-representable lower proposal limit. */
    const double ScalarMinimum;
    /** @brief Inclusive finite float32-representable upper proposal limit. */
    const double ScalarMaximum;
    /** @brief Requires the exact seven-field schema, valid identifiers and ordered numeric ranges without defaults or coercion. */
    explicit LivePersistentScalarGrant(const JsonValue& value);
};
}
