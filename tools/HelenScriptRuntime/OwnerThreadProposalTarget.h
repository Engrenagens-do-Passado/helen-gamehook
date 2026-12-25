#pragma once
#include "LiveProposalTarget.h"
#include "NativeEventMailbox.h"
#include "OwnerThreadHandoff.h"
#include <atomic>
#include <optional>

namespace helen::script {
/** @brief Supervisor-side native target that preserves captured inputs and awaits owner execution without blocking game callbacks. */
class OwnerThreadProposalTarget final : public LiveProposalTarget {
private:
    /** @brief Source context and shutdown signals outlive all supervisor waits. */
    NativeEventMailbox& Source;
    /** @brief Owner-created fixed handoff outlives this target and both executing threads. */
    OwnerThreadHandoff& Handoff;
    /** @brief One-time bound supervisor identity; zero explicitly denotes no Begin call yet. */
    std::atomic<DWORD> Submitter{0};
    /** @brief Borrowed exit signal exists only after supervisor lifetime binding and stays valid through every Apply wait. */
    std::optional<HANDLE> WorkerExit;
    /** @brief Exact native input captured before worker dispatch; absent outside a Begin/Apply interval. */
    std::optional<NativeEventPacket> Pending;
public:
    /** @brief Borrows native lifetime owners without starting threads, authorizing operations or mutating state. */
    OwnerThreadProposalTarget(NativeEventMailbox& source, OwnerThreadHandoff& handoff);
    /** @brief Requires a valid live worker signal and binds the submitting thread before owner work can be requested. */
    void BindWorkerLifetime(HANDLE workerExit) override;
    /** @brief Captures one native request on the supervisor and binds the handoff's submitting role once. */
    void Begin(const NativeEventPacket& request) override;
    /** @brief Copies a correlated proposal and waits only on the supervisor for execution, revocation or shutdown. */
    std::optional<NativeEventPacket> Apply(const NativeEventPacket& request, std::span<const double> values) override;
    /** @brief Drops only an unqueued captured request on the same supervisor; Apply owns draining any queued work. */
    void Cancel() noexcept override;
private:
    /** @brief Checks current native lifetime without reading any worker-owned identity. */
    bool IsCurrent(const NativeEventPacket& request) const noexcept;
    /** @brief Rejects cross-thread lifecycle calls before touching captured request state. */
    void RequireSubmitter() const;
    /** @brief Drains exactly one queued completion, cancelling Pending work when the source lifetime changes. */
    std::optional<NativeEventPacket> Await(const NativeEventPacket& request);
    /** @brief Checks the borrowed worker signal without waiting and surfaces invalid-handle failures. */
    bool WorkerExited() const;
};
}
