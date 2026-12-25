#include "LivePersistentScalarTarget.h"
#include "PersistentIniWrite.h"
#include <bit>
#include <limits>
#include <stdexcept>

namespace helen::script {
LivePersistentScalarTarget::LivePersistentScalarTarget(PersistentIniSetting& setting, FileWriteRoutingService& routing,
    RuntimeValueStore& store, std::string slot, std::int32_t persistentMinimum, std::int32_t persistentMaximum,
    double scalarMinimum, double scalarMaximum)
    : Setting(setting), Store(store), Slot(std::move(slot)), PersistentRange(persistentMinimum, persistentMaximum, true),
      ScalarRange(scalarMinimum, scalarMaximum, false), Writer(setting, routing) {
    if (Slot.empty() || scalarMinimum < static_cast<double>(std::numeric_limits<float>::lowest()) ||
        scalarMaximum > static_cast<double>(std::numeric_limits<float>::max())) {
        throw std::invalid_argument("Persistent scalar target requires a slot and representable bounds");
    }
    (void)ReadBaseline();
}
double LivePersistentScalarTarget::ReadBaseline() const {
    const auto value = Store.TryGetDouble(Slot);
    if (!value.has_value()) { throw std::invalid_argument("Persistent scalar target requires an existing native slot"); }
    ScalarRange.Validate(*value);
    return *value;
}
bool LivePersistentScalarTarget::SameScalar(double left, double right) noexcept {
    return std::bit_cast<std::uint64_t>(left) == std::bit_cast<std::uint64_t>(right);
}
void LivePersistentScalarTarget::Begin(const NativeEventPacket& request) {
    if (Pending || Writer.IsLocked()) { throw std::logic_error("Persistent scalar target is pending or locked for recovery"); }
    const double baseline = ReadBaseline();
    auto snapshot = Setting.Capture();
    if (!SameScalar(ReadBaseline(), baseline)) { throw std::runtime_error("Native scalar changed during persistent baseline capture"); }
    Pending = std::make_unique<const PersistentScalarOperation>(request, std::move(snapshot), baseline);
}
std::optional<NativeEventPacket> LivePersistentScalarTarget::Apply(const NativeEventPacket& request, std::span<const double> values) {
    if (!Pending) { throw std::logic_error("Persistent scalar target has no pending operation"); }
    const auto pending = std::move(Pending);
    if (request.EventId != pending->Request.EventId || request.Ticket != pending->Request.Ticket ||
        request.Generation != pending->Request.Generation || values.size() != 2) {
        throw std::invalid_argument("Persistent scalar proposal identity or shape does not match its native operation");
    }
    PersistentRange.Validate(values[0]);
    ScalarRange.Validate(values[1]);
    const double narrowed = static_cast<double>(static_cast<float>(values[1]));
    ScalarRange.Validate(narrowed);
    if (!SameScalar(ReadBaseline(), pending->ScalarBaseline)) {
        throw std::runtime_error("Native scalar baseline is stale; no persistent write was attempted");
    }
    const std::string encoded = std::to_string(static_cast<std::int32_t>(values[0]));
    auto operation = Writer.Begin(pending->Snapshot, encoded);
    if (!Store.CompareExchangeDouble(Slot, pending->ScalarBaseline, values[1])) {
        throw std::runtime_error("Native scalar changed after persistent save; recovery required");
    }
    if (!SameScalar(ReadBaseline(), narrowed)) { throw std::runtime_error("Published scalar failed readback; recovery required"); }
    operation->Complete();
    return NativeEventPacket(request.EventId, request.Ticket, request.Generation, std::array<double,2>{values[0], narrowed});
}
void LivePersistentScalarTarget::Cancel() noexcept { Pending.reset(); }
bool LivePersistentScalarTarget::IsLocked() const noexcept { return Writer.IsLocked(); }
const std::optional<std::filesystem::path>& LivePersistentScalarTarget::RecoveryPath() const noexcept { return Writer.RecoveryPath(); }
}
