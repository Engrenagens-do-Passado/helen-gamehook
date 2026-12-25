#pragma once
#include "LiveProposalTarget.h"
#include "NativeHandle.h"
#include <atomic>
#include <stdexcept>

namespace helen::script::tests {
/** @brief Test-only gate around a real target, deterministically delaying its first dispatch after native baseline capture. */
class GatedProposalTarget final : public LiveProposalTarget {
private:
    /** @brief Actual production target performs all capture, validation and mutation; the gate never simulates effects. */
    LiveProposalTarget& Target;
    /** @brief Signals that the first native precondition capture completed. */
    sandbox::NativeHandle Captured;
    /** @brief Test producer explicitly releases the supervisor after changing generation, lifetime or baseline. */
    sandbox::NativeHandle Released;
    /** @brief Signals actual application or cancellation, so a failed cancellation check cannot hide behind a timeout. */
    sandbox::NativeHandle Finished;
    /** @brief Supervisor-only first-entry flag; subsequent operations exercise the same target without a gate. */
    bool First = true;
    /** @brief Counts actual successful production Apply calls observed by the fixture producer. */
    std::atomic<unsigned> Applied{0};
    /** @brief Counts production Cancel calls after explicit revocation or failure. */
    std::atomic<unsigned> Cancelled{0};
public:
    /** @brief Creates only test notifications; target and handles must outlive the joined supervisor. */
    explicit GatedProposalTarget(LiveProposalTarget& target)
        : Target(target), Captured(CreateNotification()), Released(CreateNotification()), Finished(CreateNotification()) {}
    /** @brief Captures real native state, then blocks the first dispatch at a deterministic test-only boundary. */
    void Begin(const NativeEventPacket& request) override {
        Target.Begin(request);
        if (First) {
            First = false;
            Signal(Captured.Get());
            Wait(Released.Get());
        }
    }
    /** @brief Delegates actual mutation and signals its completion without inventing a successful result. */
    std::optional<NativeEventPacket> Apply(const NativeEventPacket& request, std::span<const double> values) override {
        const auto publication = Target.Apply(request, values);
        Applied.fetch_add(1);
        Signal(Finished.Get());
        return publication;
    }
    /** @brief Delegates actual revocation and exposes disposition to the test thread. */
    void Cancel() noexcept override {
        Target.Cancel();
        Cancelled.fetch_add(1);
        if (!SetEvent(Finished.Get())) { std::terminate(); }
    }
    /** @brief Waits only in the fixture harness until preconditions are captured. */
    void WaitCaptured() { Wait(Captured.Get()); }
    /** @brief Releases the first capture gate after a deterministic fixture state change. */
    void Release() { Signal(Released.Get()); }
    /** @brief Waits only in the fixture harness for a real application or cancellation disposition. */
    void WaitFinished() { Wait(Finished.Get()); }
    /** @brief Returns actual successful target applications for cancellation assertions. */
    unsigned Applications() const noexcept { return Applied.load(); }
    /** @brief Returns actual target cancellations for cancellation assertions. */
    unsigned Cancellations() const noexcept { return Cancelled.load(); }
private:
    /** @brief Creates a checked manual-reset non-inheritable fixture notification. */
    static HANDLE CreateNotification() {
        HANDLE event = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        if (!event) { throw std::runtime_error("Cannot create native target fixture gate"); }
        return event;
    }
    /** @brief Signals a valid fixture notification or fails explicitly. */
    static void Signal(HANDLE event) {
        if (!SetEvent(event)) { throw std::runtime_error("Cannot signal native target fixture gate"); }
    }
    /** @brief Bounds every fixture-only wait so a missing signal becomes a console failure, never an indefinite hang. */
    static void Wait(HANDLE event) {
        if (WaitForSingleObject(event, 5000) != WAIT_OBJECT_0) { throw std::runtime_error("Native target fixture gate expired"); }
    }
};
}
