#include "NumericStateCodec.h"
#include "LiveProfileReader.h"
#include <HelenHook/JsonParser.h>
#include <stdexcept>
#include <utility>
#include <algorithm>

namespace helen::script {
double NumericStateCodec::DecodeField(std::uint32_t field,double native) const {
    if (field>=Fields.size()) { throw std::invalid_argument("Numeric codec field exceeds its approved mapping"); }
    return Fields[field].Decode(native);
}
NumericStateCodec::NumericStateCodec(std::vector<NumericStateField> fields) : Fields(std::move(fields)) {}
NumericStateCodec NumericStateCodec::Parse(std::string_view json) {
    if (json.empty() || json.size() > 65536) { throw std::invalid_argument("Numeric state codec exceeds document bound"); }
    const auto root = JsonParser::Parse(json);
    if (!root) { throw std::invalid_argument("Numeric state codec requires valid JSON"); }
    LiveProfileReader::Object(*root,1);
    const auto& entries = LiveProfileReader::Array(*root,"fields",31);
    if (entries.empty()) { throw std::invalid_argument("Numeric state codec requires fields"); }
    std::vector<NumericStateField> fields;
    fields.reserve(entries.size());
    for (const auto& entry : entries) { fields.emplace_back(entry); }
    return NumericStateCodec(std::move(fields));
}
std::vector<double> NumericStateCodec::Decode(std::span<const double> native) const {
    if (native.size() != Fields.size()) { throw std::invalid_argument("Native state shape differs from its codec"); }
    std::vector<double> values;
    values.reserve(Fields.size());
    for (std::size_t index=0; index<Fields.size(); ++index) { values.push_back(Fields[index].Decode(native[index])); }
    return values;
}
std::vector<double> NumericStateCodec::Encode(std::span<const double> menu) const {
    if (menu.size() != Fields.size()) { throw std::invalid_argument("Menu state shape differs from its codec"); }
    std::vector<double> values;
    values.reserve(Fields.size());
    for (std::size_t index=0; index<Fields.size(); ++index) { values.push_back(Fields[index].Encode(menu[index])); }
    return values;
}
std::vector<double> NumericStateCodec::RequireBaseline(std::span<const double> native, std::span<const double> menu) const {
    const auto decoded = Decode(native);
    auto canonical = Encode(menu);
    if (!std::equal(decoded.begin(),decoded.end(),menu.begin(),menu.end())) {
        throw std::runtime_error("Requested menu baseline differs from captured native state");
    }
    return canonical;
}
}
