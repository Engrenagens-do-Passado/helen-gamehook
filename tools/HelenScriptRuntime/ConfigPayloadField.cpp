#include "ConfigPayloadField.h"
#include "LiveProfileReader.h"
#include <HelenHook/JsonParser.h>
#include <windows.h>

namespace helen::script {
std::vector<ConfigPayloadField> ConfigPayloadField::Parse(std::string_view json) {
    if (json.empty() || json.size() > 16384) { throw std::invalid_argument("Config/payload document exceeds its bound"); }
    const auto root = JsonParser::Parse(json);
    if (!root) { throw std::invalid_argument("Config/payload document is not valid JSON"); }
    LiveProfileReader::Object(*root, 1);
    std::vector<ConfigPayloadField> result;
    for (const JsonValue& field : LiveProfileReader::Array(*root, "fields", 31)) {
        LiveProfileReader::Object(field, 6);
        const auto id = static_cast<std::uint32_t>(LiveProfileReader::Integer(field, "payloadField", 0, 63));
        const std::string section = LiveProfileReader::Text(field, "section");
        const std::string key = LiveProfileReader::Text(field, "key");
        const auto minimum = static_cast<std::int32_t>(LiveProfileReader::Integer(field, "minimum", -2147483648.0, 2147483647));
        const auto maximum = static_cast<std::int32_t>(LiveProfileReader::Integer(field, "maximum", -2147483648.0, 2147483647));
        const std::string format = LiveProfileReader::Text(field, "format");
        if (format != "boolean" && format != "integer") { throw std::invalid_argument("Config/payload format is unsupported"); }
        ConfigPayloadField link(IniNumericBinding(std::wstring(section.begin(), section.end()), std::wstring(key.begin(), key.end()),
            minimum, maximum, format == "boolean" ? IniNumberFormat::Boolean : IniNumberFormat::Integer), id);
        for (const ConfigPayloadField& prior : result) {
            if (prior.PayloadField == id ||
                (CompareStringOrdinal(prior.Config.Section.c_str(), -1, link.Config.Section.c_str(), -1, TRUE) == CSTR_EQUAL &&
                 CompareStringOrdinal(prior.Config.Key.c_str(), -1, link.Config.Key.c_str(), -1, TRUE) == CSTR_EQUAL)) {
                throw std::invalid_argument("Config/payload links repeat a field or cache key");
            }
        }
        result.push_back(std::move(link));
    }
    if (result.empty()) { throw std::invalid_argument("Config/payload document requires equality links"); }
    return result;
}
}
