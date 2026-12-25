#include "NumericStateProjection.h"
#include "LiveProfileReader.h"
#include <HelenHook/JsonParser.h>
#include <cmath>
#include <utility>

namespace helen::script {
const NumericStateSource& NumericStateProjection::RequireSource(std::uint32_t field) const {
    if (field>=Sources.size()) { throw std::invalid_argument("Numeric state field exceeds its approved projection"); }
    return Sources[field];
}
NumericStateProjection::NumericStateProjection(const Int32PayloadLayout& layout,std::size_t observationCount,
    std::vector<NumericStateSource> sources) : Layout(layout),ObservationCount(observationCount),Sources(std::move(sources)) {}
NumericStateProjection NumericStateProjection::Parse(std::string_view json,const Int32PayloadLayout& layout) {
    if (json.empty() || json.size()>16384) { throw std::invalid_argument("Numeric state source document exceeds its bound"); }
    const auto root = JsonParser::Parse(json);
    if (!root) { throw std::invalid_argument("Numeric state sources require valid JSON"); }
    LiveProfileReader::Object(*root,2);
    const auto count = static_cast<std::size_t>(LiveProfileReader::Integer(*root,"observationCount",0,31));
    const auto& fields = LiveProfileReader::Array(*root,"fields",31);
    if (fields.empty()) { throw std::invalid_argument("Numeric state sources require at least one field"); }
    std::vector<NumericStateSource> sources;
    for (const auto& field : fields) {
        LiveProfileReader::Object(field,1);
        if (field.FindMember("payload")) {
            const auto id = static_cast<std::uint32_t>(LiveProfileReader::Integer(field,"payload",0,63));
            (void)layout.RequireField(id);
            sources.emplace_back(NumericStateSourceKind::Payload,id);
        } else {
            if (count==0) { throw std::invalid_argument("Numeric state observation has no approved input"); }
            const auto index = static_cast<std::uint32_t>(LiveProfileReader::Integer(field,"observation",0,static_cast<double>(count-1)));
            sources.emplace_back(NumericStateSourceKind::Observation,index);
        }
    }
    return NumericStateProjection(layout,count,std::move(sources));
}
std::vector<double> NumericStateProjection::Project(std::span<const std::byte> payload,std::span<const double> observations) const {
    if (payload.size()!=Layout.ByteSize || observations.size()!=ObservationCount) {
        throw std::invalid_argument("Numeric state projection requires complete captured inputs");
    }
    for (double value : observations) {
        if (!std::isfinite(value) || std::trunc(value)!=value || value < -2147483648.0 || value > 2147483647.0) {
            throw std::invalid_argument("Numeric state observation is not an exact signed integer");
        }
    }
    std::vector<double> values;
    values.reserve(Sources.size());
    for (const auto& source : Sources) {
        values.push_back(source.Kind==NumericStateSourceKind::Payload ? Layout.Read(payload,source.Index) : observations[source.Index]);
    }
    return values;
}
}
