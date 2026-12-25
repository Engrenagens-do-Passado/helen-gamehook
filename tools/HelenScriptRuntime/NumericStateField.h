#pragma once
#include <cstdint>
#include <map>

namespace helen { class JsonValue; }
namespace helen::script {
/** @brief One bounded integer menu/native mapping; explicit native aliases decode but never become canonical writes. */
class NumericStateField final {
private:
    /** @brief Inclusive menu-domain lower bound, also used for unmapped native values. */
    const std::int32_t Minimum;
    /** @brief Inclusive menu-domain upper bound. */
    const std::int32_t Maximum;
    /** @brief Empty only for a declared identity field; otherwise every permitted menu value has exactly one canonical native value. */
    std::map<std::int32_t,std::int32_t> Encoder;
    /** @brief Canonical and alias native values map unambiguously to one declared menu value. */
    std::map<std::int32_t,std::int32_t> Decoder;
public:
    /** @brief Validates exact bounded field metadata, rejecting duplicate values, ambiguous aliases and empty explicit tables. */
    explicit NumericStateField(const JsonValue& root);
    /** @brief Converts an exact native integer to its declared menu value or fails; identity fields enforce their domain. */
    double Decode(double value) const;
    /** @brief Converts an exact allowed menu integer to canonical native form without accepting undefined table holes. */
    double Encode(double value) const;
private:
    /** @brief Requires finite integral signed-32-bit input before narrowing. */
    static std::int32_t Integer(double value);
    /** @brief Refuses values outside the declared menu domain. */
    void RequireDomain(std::int32_t value) const;
};
}
