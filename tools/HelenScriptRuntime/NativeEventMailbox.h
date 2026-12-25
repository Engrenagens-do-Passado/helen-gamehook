#pragma once
#include "NativeEventPacket.h"
#include "NativeEventCompletion.h"
#include "NativeSubmitStatus.h"
#include "NativeHandle.h"
#include <atomic>
#include <optional>

namespace helen::script {
/** @brief Fixed two-thread native mailbox; all game-side methods are bounded and never wait on the worker or a mutex. */
class NativeEventMailbox final {
private:
    /** @brief Total outstanding budget across queued, processing and unread-result stages. */
    static constexpr std::uint32_t Capacity=16;
    /** @brief Construction thread owns request production, completion consumption and context generation changes. */
    const DWORD Producer;
    /** @brief Set once by BindSupervisor; zero explicitly denotes an unbound consumer role. */
    std::atomic<DWORD> Supervisor{0};
    /** @brief Producer-owned slots become supervisor-readable only after RequestWritten release publication. */
    std::array<std::optional<NativeEventPacket>,Capacity> Requests;
    /** @brief Supervisor-owned result slots become producer-readable only after ResultWritten publication. */
    std::array<std::optional<NativeEventCompletion>,Capacity> Results;
    /** @brief Unsigned modular request producer index; at most Capacity ahead of RequestRead. */
    std::atomic<std::uint32_t> RequestWritten{0};
    /** @brief Request consumer index releases each slot after its copied packet is safe. */
    std::atomic<std::uint32_t> RequestRead{0};
    /** @brief Unsigned modular result producer index. */
    std::atomic<std::uint32_t> ResultWritten{0};
    /** @brief Result consumer index releases consumed or revoked proposal slots. */
    std::atomic<std::uint32_t> ResultRead{0};
    /** @brief Counts requests until completion consumption or explicit generation cancellation. */
    std::atomic<std::uint32_t> Outstanding{0};
    /** @brief Nonzero native context generation; only producer advances it and it never wraps. */
    std::atomic<std::uint64_t> ContextGeneration{1};
    /** @brief Producer-only last issued ticket; zero means no request has been issued. */
    std::uint64_t LastTicket=0;
    /** @brief Supervisor-only active request; its metadata is the sole source of proposal identity. */
    std::optional<NativeEventPacket> Processing;
    /** @brief Sticky asynchronous lifetime revocation; accepted work may be cancelled concurrently. */
    std::atomic<bool> Closed{false};
    /** @brief Auto-reset event waking the supervisor for new work or generation cancellation. */
    sandbox::NativeHandle RequestsReady;
    /** @brief Auto-reset notification of result availability; game callbacks never wait on this handle. */
    sandbox::NativeHandle ResultsReady;
    /** @brief Manual-reset lifetime stop event, observable by either supervising side. */
    sandbox::NativeHandle Stopped;
public:
    /** @brief Initializes fixed queues and valid notification handles before callback publication. */
    NativeEventMailbox();
    /** @brief Queue slots, role identity and handles have one lifetime owner; threads must stop before destruction. */
    NativeEventMailbox(const NativeEventMailbox&)=delete;
    /** @brief Prevents replacing active queue storage or resetting tickets. */
    NativeEventMailbox& operator=(const NativeEventMailbox&)=delete;
    /** @brief Assigns a distinct supervisor thread once; rebinding or using the producer thread fails. */
    void BindSupervisor();
    /** @brief Copies a valid event without waiting; changes ticket only on Accepted and returns Busy at the exact total bound. */
    NativeSubmitStatus TrySubmit(std::uint32_t eventId,std::span<const double> values,std::uint64_t& ticket);
    /** @brief Takes one current-generation request on the supervisor, cancelling stale queued work and forbidding overlapping takes. */
    std::optional<NativeEventPacket> TakeRequest();
    /** @brief Publishes bounded values using retained request metadata; returns false if that request was revoked. */
    bool Publish(std::span<const double> values);
    /** @brief Publishes a native rejection/lock with original cause and request identity without closing the worker's mailbox. */
    bool PublishFailure(NativeOperationOutcome outcome, std::exception_ptr failure);
    /** @brief Completes only an already-revoked active request without publishing values; current work cannot be silently discarded. */
    void DiscardRevoked();
    /** @brief Strict success-only consumer; native failure rethrows its original cause after reclaiming capacity, never returns empty success. */
    std::optional<NativeEventPacket> TakeCompletion();
    /** @brief Consumes one explicit success/rejection/lock on the producer, preserving failure cause and discarding revoked results. */
    std::optional<NativeEventCompletion> TakeOutcome();
    /** @brief Reclaims only revoked unread results, then observes outstanding work on the producer for exclusive admission. */
    bool HasOutstanding();
    /** @brief Explicitly replaces the producer's native context lifetime and revokes all older work without fabricating a result. */
    std::uint64_t AdvanceGeneration();
    /** @brief Returns the current native context identity for executor-side validation. */
    std::uint64_t Generation() const noexcept;
    /** @brief Observes sticky lifetime revocation without waiting; a native application admitted earlier may finish before joined shutdown. */
    bool IsClosed() const noexcept;
    /** @brief Permanently revokes work and wakes the supervisor; does not destroy storage or join external threads. */
    void Close();
    /** @brief Borrows the request notification handle for the supervisor's event-driven wait. */
    HANDLE RequestEvent() const noexcept;
    /** @brief Borrows result notification for native scheduling or a test harness, never a blocking game callback. */
    HANDLE CompletionEvent() const noexcept;
    /** @brief Borrows the permanent stop notification for worker supervision and cancellation. */
    HANDLE StopEvent() const noexcept;
private:
    /** @brief Publishes a fully constructed result under the retained active request and releases revoked work without fabricating values. */
    bool PublishOutcome(const NativeEventCompletion& completion);
    /** @brief Requires the producer role before touching its single-threaded queue state. */
    void RequireProducer() const;
    /** @brief Requires the bound supervisor before touching its active request or queue state. */
    void RequireSupervisor() const;
    /** @brief Creates one non-inheritable event or throws before the mailbox can be published. */
    static HANDLE CreateSignal(bool manualReset);
    /** @brief Notifies through a valid owned event and surfaces unexpected OS failure. */
    static void Signal(HANDLE event);
};
}
