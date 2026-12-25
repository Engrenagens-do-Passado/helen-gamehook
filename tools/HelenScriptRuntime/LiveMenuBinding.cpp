#include "LiveMenuBinding.h"
#include "LiveProfileReader.h"
#include <stdexcept>

namespace helen::script {
LiveMenuBinding::LiveMenuBinding(const JsonValue& value)
    : Name(LiveProfileReader::Identifier(value, "name")), Kind(ReadKind(value)),
      Target(ReadTarget(value, Kind)),
      Field(UsesOwnerRecipe(Kind) ? std::optional<std::uint32_t>(static_cast<std::uint32_t>(LiveProfileReader::Integer(value,"field",0,63))) : std::nullopt) {}
bool LiveMenuBinding::UsesOwnerRecipe(Operation kind) noexcept {
    return kind==Operation::ReadOwnerState || kind==Operation::CaptureOwnerCatalog || kind==Operation::ReadOwnerCatalog;
}
LiveMenuBinding::Operation LiveMenuBinding::ReadKind(const JsonValue& value) {
    const std::string kind = LiveProfileReader::Text(value, "kind");
    if (kind == "read-scalar") { return Operation::ReadScalar; }
    if (kind == "read-owner-state") { return Operation::ReadOwnerState; }
    if (kind == "capture-owner-catalog") { return Operation::CaptureOwnerCatalog; }
    if (kind == "read-owner-catalog") { return Operation::ReadOwnerCatalog; }
    if (kind == "submit") { return Operation::Submit; }
    if (kind == "status") { return Operation::Status; }
    if (kind == "cancel") { return Operation::Cancel; }
    throw std::invalid_argument("Unsupported live menu binding operation");
}
std::optional<std::string> LiveMenuBinding::ReadTarget(const JsonValue& value, Operation kind) {
    if (UsesOwnerRecipe(kind)) {
        LiveProfileReader::Object(value,4);
        return LiveProfileReader::Identifier(value,"target");
    }
    if (kind == Operation::ReadScalar || kind == Operation::Submit) {
        LiveProfileReader::Object(value, 3);
        return LiveProfileReader::Identifier(value, "target");
    }
    LiveProfileReader::Object(value, 2);
    return std::nullopt;
}
}
