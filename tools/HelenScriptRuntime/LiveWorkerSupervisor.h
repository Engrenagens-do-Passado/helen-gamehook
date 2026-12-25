#pragma once
#include "NativeEventMailbox.h"
#include "LiveEventContract.h"
#include "LiveSupervisorState.h"
#include "LiveWorkerPrincipal.h"
#include <exception>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace helen::script {
class PinnedWorkerImage;
class LiveProposalTarget;
class LiveWorkerInitialization;
/** @brief Owns the dedicated live-worker event loop; no game callback calls its blocking startup/shutdown methods. */
class LiveWorkerSupervisor final {
private:
    /** @brief Construction thread owns startup/shutdown and must stay outside loader lock for both. */
    const DWORD Owner;
    /** @brief Required native mailbox outlives this supervisor and its thread. */
    NativeEventMailbox& Mailbox;
    /** @brief Required approved image remains pinned until shutdown/join completes. */
    const PinnedWorkerImage& Image;
    /** @brief Host-selected identity for the approved Windows or Linux worker. */
    const LiveWorkerPrincipal Principal;
    /** @brief Host-approved event contracts copied before any thread starts. */
    const std::vector<LiveEventContract> Contracts;
    /** @brief Optional host-owned native operation; null explicitly selects proposal-only transport. Outlives the joined thread. */
    LiveProposalTarget* const Target;
    /** @brief Optional native startup work; absence means this worker has no saved-state initialization requirements. */
    LiveWorkerInitialization* const Initialization;
    /** @brief One-time readiness signal; used only before callback publication, never while processing UI callbacks. */
    sandbox::NativeHandle Started;
    /** @brief Atomic native status publishes initialization and immutable failure details. */
    std::atomic<LiveSupervisorState> Status{LiveSupervisorState::Created};
    /** @brief Worker-thread exception retained for checked startup/shutdown reporting after join. */
    std::exception_ptr Failure;
    /** @brief Written once before Failed release publication; thereafter immutable for lock-free diagnostic reads. */
    std::string FailureText;
    /** @brief Dedicated native supervisor thread; it owns PreparedLiveHost and all blocking pipe operations. */
    std::thread Thread;
public:
    /** @brief Captures dependencies and optional preapproved native target without launching code; target selection never comes from a worker. */
    LiveWorkerSupervisor(NativeEventMailbox& mailbox,const PinnedWorkerImage& image,LiveWorkerPrincipal principal,
        std::vector<LiveEventContract> contracts, LiveProposalTarget* target = nullptr, LiveWorkerInitialization* initialization = nullptr);
    /** @brief Revokes and joins an unfinished thread; destruction must occur outside loader lock and after callback withdrawal. */
    ~LiveWorkerSupervisor();
    /** @brief Supervisor identity and thread ownership cannot be copied. */
    LiveWorkerSupervisor(const LiveWorkerSupervisor&)=delete;
    /** @brief Prevents replacing live dependencies or resetting lifecycle state. */
    LiveWorkerSupervisor& operator=(const LiveWorkerSupervisor&)=delete;
    /** @brief Starts once and checks initialization before callbacks are published; may block only on the startup path. */
    void Start(std::string_view source);
    /** @brief Revokes pending work, joins the supervisor, and propagates any terminal failure; never call from a game callback. */
    void Stop();
    /** @brief Reads native lifecycle state without allocation, locks, waits or IPC. */
    LiveSupervisorState State() const noexcept;
    /** @brief Borrows immutable bounded failure text after Failed publication, or an empty view when no failure exists. */
    std::string_view FailureMessage() const noexcept;
private:
    /** @brief Initializes the prepared worker and processes event/stop/process-exit notifications on its owning thread. */
    void Run(std::string source) noexcept;
    /** @brief Checks startup/shutdown ownership before thread and exception state are touched. */
    void RequireOwner() const;
    /** @brief Creates a valid non-inheritable startup event or fails before publication. */
    static HANDLE CreateStartedEvent();
};
}
