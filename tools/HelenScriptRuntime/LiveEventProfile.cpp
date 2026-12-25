#include "LiveEventProfile.h"
#include "LiveProfileReader.h"
#include <stdexcept>
namespace helen::script {
LiveEventProfile::LiveEventProfile(const JsonValue& value)
    : Name(LiveProfileReader::Identifier(value, "name")),
      Contract(static_cast<std::uint32_t>(LiveProfileReader::Integer(value, "id", 1, 4294967295.0)),
          LiveProfileReader::Constraints(value, "inputs"), LiveProfileReader::Constraints(value, "outputs")),
      Target(ReadTarget(LiveProfileReader::Member(value, "target"))),
      Initialization(value.FindMember("initialize") ? std::optional<LivePersistentInput>(*value.FindMember("initialize")) : std::nullopt) {
    LiveProfileReader::Object(value, Initialization ? 6 : 5);
    if (Initialization && (!std::holds_alternative<LiveScalarGrant>(Target) || LiveProfileReader::Array(value, "inputs", 64).size() != 2)) {
        throw std::invalid_argument("Initialization requires a scalar target and exactly two native inputs");
    }
    const std::size_t outputs = LiveProfileReader::Array(value, "outputs", 64).size();
    if (std::holds_alternative<LiveScalarGrant>(Target)) {
        if (outputs != 1) { throw std::invalid_argument("Scalar event requires exactly one output"); }
    } else if (std::holds_alternative<LivePersistentScalarGrant>(Target)) {
        if (outputs != 2) { throw std::invalid_argument("Persistent scalar event requires exactly two outputs"); }
    } else if (std::holds_alternative<LiveIniGrant>(Target)) {
        const auto& grant = std::get<LiveIniGrant>(Target);
        if (LiveProfileReader::Array(value, "inputs", 64).empty() || outputs != grant.Fields.size() + 1) {
            throw std::invalid_argument("INI event requires an input mask and mask-plus-fields output");
        }
    } else if (outputs == 0 || LiveProfileReader::Array(value, "inputs", 64).empty()) {
        throw std::invalid_argument("Owner transaction event requires explicit input and proposal values");
    }
}
LiveEventProfile::Grant LiveEventProfile::ReadTarget(const JsonValue& value) {
    const std::string kind = LiveProfileReader::Text(value, "kind");
    if (kind == "scalar") { return LiveScalarGrant(value); }
    if (kind == "session-ini") { return LiveIniGrant(value); }
    if (kind == "persistent-ini-scalar") { return LivePersistentScalarGrant(value); }
    if (kind == "owner-transaction") { return LiveOwnerGrant(value); }
    throw std::invalid_argument("Live event target kind is not supported");
}
}
