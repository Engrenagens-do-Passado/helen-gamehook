#pragma once
#include "NumericStateField.h"
#include <span>
#include <string_view>
#include <vector>

namespace helen::script {
/** @brief Immutable pack-declared full-state conversion used to validate native/menu baselines without game-specific encodings in native code. */
class NumericStateCodec final {
private:
    /** @brief Ordered required field mappings; shape is exact rather than sparse or default-filled. */
    const std::vector<NumericStateField> Fields;
public:
    /** @brief Parses one to 31 exact field schemas from a document capped at 64 KiB; performs no process reads or writes. */
    static NumericStateCodec Parse(std::string_view json);
    /** @brief Decodes the complete native state, rejecting missing, extra or invalid values. */
    std::vector<double> Decode(std::span<const double> native) const;
    /** @brief Decodes only one approved native field, preserving its domain and alias rules without depending on other values. */
    double DecodeField(std::uint32_t field,double native) const;
    /** @brief Encodes the complete menu state canonically, preserving caller input storage. */
    std::vector<double> Encode(std::span<const double> menu) const;
    /** @brief Requires the complete requested menu baseline to equal independently captured native state, returning canonical native values only after validation. */
    std::vector<double> RequireBaseline(std::span<const double> native, std::span<const double> menu) const;
private:
    /** @brief Owns a fully validated nonempty mapping sequence. */
    explicit NumericStateCodec(std::vector<NumericStateField> fields);
};
}
