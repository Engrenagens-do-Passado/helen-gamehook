#pragma once
#include "OwnerThreadCompletion.h"
#include "OwnerThreadOperation.h"
#include "NativeSubmitStatus.h"
#include "NativeHandle.h"
#include "OwnerThreadNotification.h"
#include <atomic>
#include <optional>

namespace helen::script {
/** @brief One-operation supervisor-to-owner handoff with fixed payload storage and no owner-side mutex or IPC wait. */
class OwnerThreadHandoff final {
private:
    /** @brief Atomic ownership states; Writing/Completing prevent another thread observing partially published storage. */
    enum class Phase { Idle, Writing, Pending, Running, Completing, Complete };
    /** @brief Construction thread is the only thread allowed to enter native operation execution. */
    const DWORD Owner;
    /** @brief Optional explicit native dispatcher; absent for manually pumped hosts, immutable after submitter publication. */
    const OwnerThreadNotification* Notification=nullptr;
    /** @brief Explicitly absent until one distinct submitting thread binds once. */
    std::atomic<DWORD> Submitter{0};
    /** @brief Transfers exclusive access to Request, Outcome and Failure between the two native threads. */
    std::atomic<Phase> State{Phase::Idle};
    /** @brief Sticky revocation; already Running work may finish but new work cannot be admitted. */
    std::atomic<bool> Closed{false};
    /** @brief Fixed copied packet storage, occupied until completion consumption. */
    std::optional<NativeEventPacket> Request;
    /** @brief Owner-produced verified packet, transferred under the same phase release/acquire as completion and cleared before reuse. */
    std::optional<NativeEventPacket> Publication;
    /** @brief Fixed worker-proposal copy, kept separate from the original native request/baseline. */
    std::array<double, 64> Proposal{};
    /** @brief Number of meaningful proposal values while the request is occupied; zero is an explicit empty proposal. */
    std::size_t ProposalCount = 0;
    /** @brief Execution status read only after Complete acquire; Cancelled is meaningful only after publication. */
    OwnerThreadOutcome Outcome = OwnerThreadOutcome::Cancelled;
    /** @brief Optional thrown execution error owned by the current phase writer. */
    std::exception_ptr Failure;
    /** @brief Copied on the owner after a thrown native operation, protected by completion phase publication. */
    bool MutationLocked = false;
    /** @brief Submitting-thread-only monotonic replay boundary, never reset by cancellation or completion. */
    std::uint64_t LastTicket = 0;
    /** @brief Non-inheritable auto-reset wake-up hint; consumers always check completion after a wake. */
    sandbox::NativeHandle Completed;
    /** @brief Native scheduling/test notification for a newly published request; the owner must still check Pump. */
    sandbox::NativeHandle Requested;
public:
    /** @brief Captures owner identity and creates a valid notification handle before publishing the handoff. */
    OwnerThreadHandoff();
    /** @brief The handoff's fixed storage and identities cannot be copied. */
    OwnerThreadHandoff(const OwnerThreadHandoff&) = delete;
    /** @brief Prevents replacing storage while either thread could access it. */
    OwnerThreadHandoff& operator=(const OwnerThreadHandoff&) = delete;
    /** @brief Requires external thread shutdown/join before ordinary member destruction; no implicit waiting occurs here. */
    ~OwnerThreadHandoff() = default;
    /** @brief Binds one non-owner submitting thread exactly once before any submission or completion consumption. */
    void BindSubmitter();
    /** @brief Binds one required notification on the owner before submitter startup; its lifetime must cover joined shutdown. */
    void BindNotification(const OwnerThreadNotification& notification);
    /** @brief Copies one already native-correlated packet; unread results retain capacity and reused tickets are invalid. */
    NativeSubmitStatus TrySubmit(const NativeEventPacket& request, std::span<const double> proposal);
    /** @brief Executes at most one pending operation on the owner, discarding stale generations; never waits for another thread. */
    bool Pump(std::uint64_t currentGeneration, OwnerThreadOperation& operation);
    /** @brief Consumes a published completion on the submitting thread and releases capacity without resetting replay protection. */
    std::optional<OwnerThreadCompletion> TakeCompletion();
    /** @brief Revokes only unstarted Pending work on the submitting thread; false means no cancellable pending work exists. */
    bool CancelPending();
    /** @brief Permanently closes from either native thread, cancelling pending work and waking the submitter without waiting. */
    void Close();
    /** @brief Borrows the result/close notification; spurious or delayed notifications require checking TakeCompletion again. */
    HANDLE CompletionEvent() const noexcept;
    /** @brief Borrows a request wake-up hint for native schedulers or tests, never for a blocking menu callback. */
    HANDLE RequestEvent() const noexcept;
private:
    /** @brief Completes only a successfully claimed Pending entry as cancelled; does not inspect or mutate its packet. */
    bool TryCancel();
    /** @brief Verifies the one bound submitting identity before accessing its private replay or completion state. */
    void RequireSubmitter() const;
    /** @brief Creates a non-inheritable notification or fails before object construction completes. */
    static HANDLE CreateSignal();
    /** @brief Signals the retained valid handle; operating-system failure is surfaced rather than hidden. */
    void Signal();
};
}
