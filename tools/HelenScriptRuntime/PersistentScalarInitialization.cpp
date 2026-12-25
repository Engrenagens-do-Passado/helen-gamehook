#include "PersistentScalarInitialization.h"
#include <charconv>
#include <stdexcept>

namespace helen::script {
PersistentScalarInitialization::PersistentScalarInitialization(PersistentIniSetting& setting, LiveProposalTarget& target,
    LiveEventContract contract)
    : Setting(setting), Target(target), Contract(std::move(contract)), Request(Contract.Id(), 1, 1, {}) {}
PersistentScalarInitialization::~PersistentScalarInitialization() { Cancel(); }
std::uint32_t PersistentScalarInitialization::EventId() const noexcept { return Contract.Id(); }
std::array<double, 2> PersistentScalarInitialization::Begin() {
    if (Used) { throw std::logic_error("Persistent scalar initialization is one-shot"); }
    Used = true;
    auto captured = Setting.Capture();
    std::array<double, 2> input{0, 0};
    if (captured.Value) {
        std::int32_t number = 0;
        const std::string& text = *captured.Value;
        const auto parsed = std::from_chars(text.data(), text.data() + text.size(), number);
        if (parsed.ec != std::errc() || parsed.ptr != text.data() + text.size()) {
            throw std::invalid_argument("Saved initialization value is not an exact int32");
        }
        input = {1, static_cast<double>(number)};
    }
    Contract.ValidateInputs(input);
    Pending = std::make_unique<const PersistentIniSnapshot>(std::move(captured));
    try { Target.Begin(Request); }
    catch (...) { Cancel(); throw; }
    return input;
}
void PersistentScalarInitialization::Apply(std::span<const double> values) {
    if (!Pending) { throw std::logic_error("Persistent scalar initialization has no pending baseline"); }
    const auto captured = std::move(Pending);
    try {
        Contract.ValidateOutputs(values);
        Setting.RequireCurrent(*captured);
        Target.Apply(Request, values);
    } catch (...) { Target.Cancel(); throw; }
}
void PersistentScalarInitialization::Cancel() noexcept {
    Used = true;
    if (Pending) { Target.Cancel(); Pending.reset(); }
}
}
