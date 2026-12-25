#include "LiveEventContract.h"
#include "LiveEventCodec.h"
#include <stdexcept>
#include <utility>

namespace helen::script {
LiveEventContract::LiveEventContract(std::uint32_t id, std::vector<LiveNumberConstraint> inputs,
    std::vector<LiveNumberConstraint> outputs) : EventId(id), Inputs(std::move(inputs)), Outputs(std::move(outputs)) {
    if (EventId == 0 || Inputs.size() > LiveEventCodec::MaximumValues || Outputs.size() > LiveEventCodec::MaximumValues) {
        throw std::invalid_argument("Live event contract has invalid identity or arity");
    }
}
std::uint32_t LiveEventContract::Id() const noexcept { return EventId; }
void LiveEventContract::ValidateInputs(std::span<const double> values) const { Validate(values, Inputs); }
void LiveEventContract::ValidateOutputs(std::span<const double> values) const { Validate(values, Outputs); }
void LiveEventContract::Validate(std::span<const double> values, const std::vector<LiveNumberConstraint>& constraints) {
    if (values.size() != constraints.size()) { throw std::invalid_argument("Live event vector has the wrong approved arity"); }
    for (std::size_t index = 0; index < values.size(); ++index) { constraints[index].Validate(values[index]); }
}
}
