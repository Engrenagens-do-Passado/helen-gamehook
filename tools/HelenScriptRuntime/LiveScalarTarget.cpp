#include "LiveScalarTarget.h"
#include <HelenHook/RuntimeValueStore.h>
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace helen::script {
LiveScalarTarget::LiveScalarTarget(RuntimeValueStore& store, std::string slot, double minimum, double maximum)
    : Store(store), Slot(std::move(slot)), Minimum(minimum), Maximum(maximum) {
    if (Slot.empty() || !std::isfinite(Minimum) || !std::isfinite(Maximum) || Minimum > Maximum ||
        Minimum < static_cast<double>(std::numeric_limits<float>::lowest()) ||
        Maximum > static_cast<double>(std::numeric_limits<float>::max())) {
        throw std::invalid_argument("Live scalar target requires a slot and ordered finite float32 bounds");
    }
    (void)ReadBaseline();
}
double LiveScalarTarget::ReadBaseline() const {
    const std::optional<double> baseline = Store.TryGetDouble(Slot);
    if (!baseline.has_value() || !std::isfinite(*baseline) || *baseline < Minimum || *baseline > Maximum) {
        throw std::invalid_argument("Live scalar target requires an existing in-range native slot");
    }
    return *baseline;
}
void LiveScalarTarget::Begin(const NativeEventPacket& request) {
    if (Pending.has_value()) { throw std::logic_error("Live scalar target already has a pending operation"); }
    const std::array<double, 1> baseline{ReadBaseline()};
    Pending.emplace(request.EventId, request.Ticket, request.Generation, baseline);
}
std::optional<NativeEventPacket> LiveScalarTarget::Apply(const NativeEventPacket& request, std::span<const double> values) {
    if (!Pending.has_value()) { throw std::logic_error("Live scalar target has no pending operation"); }
    const NativeEventPacket pending = *Pending;
    Pending.reset();
    if (pending.EventId != request.EventId || pending.Ticket != request.Ticket || pending.Generation != request.Generation) {
        throw std::invalid_argument("Live scalar target proposal does not match its native operation");
    }
    if (values.size() != 1 || !std::isfinite(values[0]) || values[0] < Minimum || values[0] > Maximum) {
        throw std::invalid_argument("Live scalar target proposal is outside its approved bounds");
    }
    const double narrowed = static_cast<double>(static_cast<float>(values[0]));
    if (narrowed < Minimum || narrowed > Maximum) {
        throw std::invalid_argument("Live scalar target float32 rounding is outside its approved bounds");
    }
    if (!Store.CompareExchangeDouble(Slot, pending.Values()[0], values[0])) {
        throw std::runtime_error("Live scalar target native baseline changed; proposal was not applied");
    }
    const double actual = ReadBaseline();
    if (actual != narrowed) { throw std::runtime_error("Live scalar target failed native readback"); }
    return NativeEventPacket(request.EventId, request.Ticket, request.Generation, std::array<double,1>{actual});
}
void LiveScalarTarget::Cancel() noexcept { Pending.reset(); }
}
