#include "LiveIniGrant.h"
#include "LiveProfileReader.h"
#include <windows.h>
#include <cmath>
#include <stdexcept>
namespace helen::script {
LiveIniGrant::LiveIniGrant(const JsonValue& value)
    : Route(LiveProfileReader::Identifier(value, "route")),
      AllowedMask(static_cast<std::uint32_t>(LiveProfileReader::Integer(value, "allowedMask", 1, 2147483647))), Fields(ReadFields(value)) {
    LiveProfileReader::Object(value, 4);
    if (LiveProfileReader::Text(value, "kind") != "session-ini" || Fields.empty() || (AllowedMask >> Fields.size()) != 0) {
        throw std::invalid_argument("Session INI grant has no fields or exceeds its declared mask");
    }
}
std::vector<IniNumericBinding> LiveIniGrant::ReadFields(const JsonValue& value) {
    std::vector<IniNumericBinding> fields;
    for (const JsonValue& field : LiveProfileReader::Array(value, "fields", 31)) {
        LiveProfileReader::Object(field, field.FindMember("choices") ? 6 : 5);
        const std::string section = LiveProfileReader::Text(field, "section");
        const std::string key = LiveProfileReader::Text(field, "key");
        const auto minimum = static_cast<std::int32_t>(LiveProfileReader::Integer(field, "minimum", -2147483648.0, 2147483647));
        const auto maximum = static_cast<std::int32_t>(LiveProfileReader::Integer(field, "maximum", -2147483648.0, 2147483647));
        const std::string format = LiveProfileReader::Text(field, "format");
        if (format != "integer" && format != "boolean") { throw std::invalid_argument("INI grant has an unsupported numeric format"); }
        const IniNumericBinding binding(std::wstring(section.begin(), section.end()), std::wstring(key.begin(), key.end()),
            minimum, maximum, format == "integer" ? IniNumberFormat::Integer : IniNumberFormat::Boolean, ReadChoices(field));
        for (const IniNumericBinding& prior : fields) {
            if (CompareStringOrdinal(prior.Section.c_str(), -1, binding.Section.c_str(), -1, TRUE) == CSTR_EQUAL &&
                CompareStringOrdinal(prior.Key.c_str(), -1, binding.Key.c_str(), -1, TRUE) == CSTR_EQUAL) {
                throw std::invalid_argument("INI grant contains duplicate named fields");
            }
        }
        fields.push_back(binding);
    }
    return fields;
}
std::optional<std::vector<std::int32_t>> LiveIniGrant::ReadChoices(const JsonValue& field) {
    if (!field.FindMember("choices")) { return std::nullopt; }
    std::vector<std::int32_t> choices;
    for (const JsonValue& value : LiveProfileReader::Array(field, "choices", 64)) {
        const auto number = value.AsNumber();
        if (!number || !std::isfinite(*number) || std::trunc(*number) != *number || *number < -2147483648.0 || *number > 2147483647.0) {
            throw std::invalid_argument("INI choices must contain signed 32-bit integers");
        }
        choices.push_back(static_cast<std::int32_t>(*number));
    }
    return choices;
}
}
