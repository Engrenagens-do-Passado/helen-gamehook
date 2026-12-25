#include "NumericStateField.h"
#include "LiveProfileReader.h"
#include <cmath>
#include <stdexcept>

namespace helen::script {
NumericStateField::NumericStateField(const JsonValue& root)
    : Minimum(static_cast<std::int32_t>(LiveProfileReader::Integer(root,"minimum",-2147483648.0,2147483647.0))),
      Maximum(static_cast<std::int32_t>(LiveProfileReader::Integer(root,"maximum",-2147483648.0,2147483647.0))) {
    const bool mapped = root.FindMember("mapping") != nullptr;
    LiveProfileReader::Object(root,mapped ? 3 : 2);
    if (Minimum > Maximum) { throw std::invalid_argument("Numeric state domain is inverted"); }
    if (!mapped) { return; }
    const auto& entries = LiveProfileReader::Array(root,"mapping",32);
    if (entries.empty()) { throw std::invalid_argument("Explicit numeric mapping must not be empty"); }
    for (const auto& entry : entries) {
        const bool aliases = entry.FindMember("aliases") != nullptr;
        LiveProfileReader::Object(entry,aliases ? 3 : 2);
        const auto menu = Integer(LiveProfileReader::Number(entry,"menu"));
        const auto native = Integer(LiveProfileReader::Number(entry,"native"));
        RequireDomain(menu);
        if (!Encoder.emplace(menu,native).second || !Decoder.emplace(native,menu).second) {
            throw std::invalid_argument("Numeric mapping has duplicate menu or native values");
        }
        if (aliases) {
            const auto& values = LiveProfileReader::Array(entry,"aliases",32);
            if (values.empty()) { throw std::invalid_argument("Explicit numeric aliases must not be empty"); }
            for (const auto& value : values) {
                const auto number = value.AsNumber();
                if (!number || !Decoder.emplace(Integer(*number),menu).second) { throw std::invalid_argument("Numeric aliases must be exact unique native integers"); }
            }
        }
    }
}
std::int32_t NumericStateField::Integer(double value) {
    if (!std::isfinite(value) || std::trunc(value) != value || value < -2147483648.0 || value > 2147483647.0) {
        throw std::invalid_argument("Numeric state requires exact signed integers");
    }
    return static_cast<std::int32_t>(value);
}
void NumericStateField::RequireDomain(std::int32_t value) const {
    if (value < Minimum || value > Maximum) { throw std::invalid_argument("Numeric state value exceeds its declared domain"); }
}
double NumericStateField::Decode(double value) const {
    const auto native = Integer(value);
    if (Decoder.empty()) { RequireDomain(native); return native; }
    const auto found = Decoder.find(native);
    if (found == Decoder.end()) { throw std::invalid_argument("Native value has no approved menu mapping"); }
    return found->second;
}
double NumericStateField::Encode(double value) const {
    const auto menu = Integer(value);
    RequireDomain(menu);
    if (Encoder.empty()) { return menu; }
    const auto found = Encoder.find(menu);
    if (found == Encoder.end()) { throw std::invalid_argument("Menu value has no approved native mapping"); }
    return found->second;
}
}
