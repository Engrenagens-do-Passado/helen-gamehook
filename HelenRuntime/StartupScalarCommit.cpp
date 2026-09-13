#include <HelenHook/StartupScalarCommit.h>
#include <HelenHook/RuntimeValueStore.h>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace helen {
StartupScalarCommit::StartupScalarCommit(RuntimeValueStore& store, std::string slotId, double minimum, double maximum)
    : Store(store), SlotId(std::move(slotId)), Minimum(minimum), Maximum(maximum),
      ExpectedInitial(CaptureInitial(Store, SlotId, Minimum, Maximum)) {}

double StartupScalarCommit::CaptureInitial(RuntimeValueStore& store, const std::string& slotId, double minimum, double maximum) {
    if (slotId.empty() || !std::isfinite(minimum) || !std::isfinite(maximum) || minimum > maximum ||
        minimum < static_cast<double>(std::numeric_limits<float>::lowest()) ||
        maximum > static_cast<double>(std::numeric_limits<float>::max())) {
        throw std::invalid_argument("Startup scalar policy requires a slot and ordered finite float32 bounds");
    }
    const std::optional<double> initial = store.TryGetDouble(slotId);
    if (!initial.has_value() || !std::isfinite(initial.value()) || initial.value() < minimum || initial.value() > maximum) {
        throw std::invalid_argument("Startup scalar policy requires an existing in-range slot");
    }
    return initial.value();
}

void StartupScalarCommit::Commit(double value) {
    if (Consumed) {
        throw std::logic_error("Startup scalar transaction was already consumed");
    }
    Consumed = true;
    if (!std::isfinite(value) || value < Minimum || value > Maximum) {
        throw std::invalid_argument("Startup scalar proposal is outside its approved finite bounds");
    }
    const double storedValue = static_cast<double>(static_cast<float>(value));
    if (storedValue < Minimum || storedValue > Maximum) {
        throw std::invalid_argument("Startup scalar float32 rounding is outside its approved bounds");
    }
    const std::optional<double> current = Store.TryGetDouble(SlotId);
    if (!current.has_value() || current.value() != ExpectedInitial) {
        throw std::logic_error("Startup scalar slot changed during evaluation");
    }
    if (!Store.SetDouble(SlotId, value)) {
        throw std::runtime_error("Startup scalar storage rejected the proposal");
    }
}
}
