#pragma once
#include "BoundLivePack.h"
#include "PinnedWorkerImage.h"
#include "LiveWorkerSupervisor.h"
#include "LiveMenuStatus.h"
#include <memory>

namespace helen { class RuntimeLayout; }
namespace helen::script {
class OwnerTransactionFactory;
/** @brief Owns loaded host authority, pinned worker identity and one retained pack session; all lifecycle calls stay outside loader lock. */
class PreparedLivePack final {
private:
#ifdef HELEN_PROTON_WORKER
    /** @brief Host approval digest for the isolated Linux interpreter. */
    using PrincipalOwner = std::string;
#else
    /** @brief Owns the OS-allocated derived SID without creating or removing its installed container. */
    using PrincipalOwner = std::unique_ptr<void, decltype(&FreeSid)>;
#endif
    /** @brief Required native producer/lifecycle owner; callbacks must use this thread until explicit game-thread binding is integrated. */
    const DWORD Owner;
    /** @brief Constructed before recipe binding and destroyed after joined supervision and bound targets; native references remain stable. */
    const std::unique_ptr<NativeEventMailbox> Mailbox;
    /** @brief Bound targets and approved contracts outlive worker shutdown and pending cancellation. */
    const std::unique_ptr<BoundLivePack> Bound;
    /** @brief Verified image stays pinned until the supervisor has joined. */
    const std::unique_ptr<PinnedWorkerImage> Image;
    /** @brief Derived installed identity retained for worker authentication and launch. */
    const PrincipalOwner Principal;
    /** @brief Bounded immutable snapshot of pack JavaScript, not a live filesystem reference. */
    const std::string Source;
    /** @brief Required native scalar store outlives this session and exposes atomic committed reads without worker IPC. */
    const RuntimeValueStore& Values;
    /** @brief Retains the own-pack immutable numeric layout; absent only when no menu was approved. */
    const std::shared_ptr<const X86ExternalInterfaceDefinition> Interface;
    /** @brief Producer-only ownership of the sole menu completion; absent outside an accepted pending operation. */
    std::optional<std::uint64_t> MenuTicket;
    /** @brief Retained producer-side outcome, superseded by terminal session state when read. */
    LiveMenuStatus MenuStatus = LiveMenuStatus::Idle;
    /** @brief Last consumed menu-operation failure retained for native diagnostics; absent after new admission or explicit cancellation. */
    std::exception_ptr MenuFailureCause;
    /** @brief Last-owned dependency shuts down first; destructor must never run under DllMain. */
    LiveWorkerSupervisor Supervisor;
public:
    /** @brief Validates profile ownership before optional native recipe construction, binds own-pack resources and pins its image without starting a worker or granting permissions. */
    static std::unique_ptr<PreparedLivePack> Create(const RuntimeLayout& layout, const LoadedBuildPack& pack,
        RuntimeValueStore& values, const FileWriteRouteResolver& resolver, FileWriteRoutingService* routing,
        OwnerTransactionFactory* ownerFactory = nullptr);
    /** @brief Executes admitted transactions only on this ready session's owner boundary; never waits for a worker reply. */
    std::size_t PumpOwnerTransactions();
    /** @brief A retained worker, native queues and identity pins have exactly one owner. */
    PreparedLivePack(const PreparedLivePack&) = delete;
    /** @brief Prevents substituting active worker dependencies or callback authority. */
    PreparedLivePack& operator=(const PreparedLivePack&) = delete;
    /** @brief Initializes the retained worker and waits for readiness only before native callback publication. */
    void Start();
    /** @brief Revokes callbacks, joins the worker and reports terminal failures; requires lifecycle owner outside loader lock. */
    void Stop();
    /** @brief Validates a native callback name and numeric contract before bounded enqueue; never waits for JavaScript or file IO. */
    NativeSubmitStatus TrySubmit(std::string_view name, std::span<const double> values, std::uint64_t& ticket);
    /** @brief Claims only approved menu names; validates borrowed numeric records before nonwaiting native reads or event submission, throwing on invalid owned calls. */
    bool TryDispatchMenu(std::string_view name, std::span<const std::byte> arguments, unsigned count, std::span<std::byte> result);
    /** @brief Borrows immutable independently approved menu names for preactivation registry construction; null means no menu authority. */
    const LiveMenuProfile* MenuApproval() const noexcept;
    /** @brief Consumes one completion on the native producer thread without waiting. */
    std::optional<NativeEventPacket> TakeCompletion();
    /** @brief Consumes an explicit native disposition without throwing its operation failure, updating only matching menu ownership. */
    std::optional<NativeEventCompletion> TakeOutcome();
    /** @brief Returns the retained menu-operation cause on the producer thread; does not conflate it with worker failure. */
    std::exception_ptr MenuFailure() const;
    /** @brief Revokes older UI-context operations on the producer thread without writing native resources. */
    std::uint64_t AdvanceGeneration();
    /** @brief Reads atomic native worker lifecycle status. */
    LiveSupervisorState State() const noexcept;
    /** @brief Borrows immutable diagnostics only after terminal failure has been published. */
    std::string_view FailureMessage() const noexcept;
    /** @brief Borrows the native completion notification for scheduling; game callbacks must not wait on it. */
    HANDLE CompletionEvent() const noexcept;
    /** @brief Borrows the native terminal notification for owner-side scheduling and tests. */
    HANDLE StopEvent() const noexcept;
private:
    /** @brief Retains already validated objects and creates native queue/supervisor state without starting threads. */
    PreparedLivePack(std::unique_ptr<NativeEventMailbox> mailbox, std::unique_ptr<BoundLivePack> bound, std::unique_ptr<PinnedWorkerImage> image, PrincipalOwner principal,
        std::string source, const RuntimeValueStore& values, std::shared_ptr<const X86ExternalInterfaceDefinition> interfaceDefinition);
    /** @brief Reads lifecycle status and consumes at most the sole menu-owned completion without waiting. */
    LiveMenuStatus ReadMenuStatus();
    /** @brief Requires an empty native channel before claiming its completion for one menu operation. */
    NativeSubmitStatus SubmitMenu(std::string_view name, std::span<const double> values);
};
}
