#pragma once
#include "LiveScriptProfile.h"
#include "LiveProposalRouter.h"
#include "PersistentIniSetting.h"
#include "PersistentScalarInitialization.h"
#include "LiveWorkerInitialization.h"
#include "ApprovedOwnerTransaction.h"
#include <HelenHook/LoadedBuildPack.h>
#include <HelenHook/SessionIniOverlay.h>
#include <memory>
#include <functional>

namespace helen { class RuntimeValueStore; class FileWriteRouteResolver; }
namespace helen::script {
/** @brief Owns fully resolved native operations for exactly one approved pack profile, without launching a worker or publishing hooks. */
class BoundLivePack final : public LiveWorkerInitialization {
public:
    /** @brief Immutable approved metadata retained for event lookup and prepared worker activation. */
    const LiveScriptProfile Profile;
private:
    /** @brief Native session publishers outlive the targets that capture their file baselines. */
    const std::vector<std::unique_ptr<helen::SessionIniOverlay>> Overlays;
    /** @brief Persistent selectors outlive every proposal target that borrows their approved paths and key. */
    const std::vector<std::unique_ptr<PersistentIniSetting>> Settings;
    /** @brief Sole owners of resolved operations; required runtime stores/routing services outlive the joined worker. */
    const std::vector<std::unique_ptr<LiveProposalTarget>> Targets;
    /** @brief Non-owning owner-thread dispatch references; their exact objects are owned by Targets. */
    const std::vector<std::reference_wrapper<ApprovedOwnerTransaction>> OwnerTransactions;
    /** @brief One-shot startup readers are destroyed before their borrowed scalar targets and persistent selectors. */
    const std::vector<std::unique_ptr<PersistentScalarInitialization>> Initializers;
    /** @brief Destroyed before targets, so any pending capture is canceled while dependencies still exist. */
    LiveProposalRouter Router;
public:
    /** @brief Validates pack/profile/resource ownership completely before returning an activatable native operation set. */
    static std::unique_ptr<BoundLivePack> Create(const LiveScriptProfile& profile, const LoadedBuildPack& pack,
        RuntimeValueStore& values, const FileWriteRouteResolver& resolver, FileWriteRoutingService* routing,
        std::vector<std::unique_ptr<ApprovedOwnerTransaction>> ownerTransactions = {});
    /** @brief Pumps only admitted native transactions at their owning-thread boundary; never waits for the worker. */
    std::size_t PumpOwnerTransactions();
    /** @brief Reads a fixed field from this profile's retained native recipe; no cross-pack lookup or worker request occurs. */
    double ReadOwnerField(std::string_view recipe,std::uint32_t field) const;
    /** @brief Captures only a retained own-pack recipe catalog; returns the validated numeric snapshot length. */
    std::size_t CaptureOwnerCatalog(std::string_view recipe,std::uint32_t catalog);
    /** @brief Reads a bounded captured catalog value from a retained own-pack native registration. */
    double ReadOwnerCatalogValue(std::string_view recipe,std::uint32_t catalog,std::uint32_t index) const;
    /** @brief Rejects foreign profile/lifecycle identity before any trusted recipe factory or resource binding is entered. */
    static void RequireProfileOwnership(const LiveScriptProfile& profile, const LoadedBuildPack& pack);
    /** @brief Bound resource lifetime and exclusive pending operation authority cannot be copied. */
    BoundLivePack(const BoundLivePack&) = delete;
    /** @brief Prevents replacing already bound native ownership. */
    BoundLivePack& operator=(const BoundLivePack&) = delete;
    /** @brief Borrows the sole prebound operation router for the serial supervisor. */
    LiveProposalTarget& Target() noexcept;
    /** @brief Exchanges initialization-only saved inputs on the supervisor thread before any hook or callback publication. */
    void Initialize(PreparedLiveHost& host) override;
    /** @brief Copies only approved numeric contracts for prepared worker session admission. */
    std::vector<LiveEventContract> Contracts() const;
    /** @brief Performs bounded exact callback lookup; an unknown native name has no event authority. */
    const LiveEventProfile* FindEvent(std::string_view name) const noexcept;
private:
    /** @brief Retains already resolved dependencies; all filesystem and grant validation happens in Create. */
    BoundLivePack(const LiveScriptProfile& profile, std::vector<std::unique_ptr<SessionIniOverlay>> overlays,
        std::vector<std::unique_ptr<PersistentIniSetting>> settings, std::vector<std::unique_ptr<LiveProposalTarget>> targets,
        std::vector<std::unique_ptr<PersistentScalarInitialization>> initializers,
        std::vector<std::reference_wrapper<ApprovedOwnerTransaction>> ownerTransactions);
    /** @brief Requires one-to-one own-pack registration/event matching before ownership transfer or resource binding. */
    static void ValidateOwnerTransactions(const LiveScriptProfile& profile,
        const std::vector<std::unique_ptr<ApprovedOwnerTransaction>>& transactions);
    /** @brief Associates approved event IDs with the already owned target at the matching validated index. */
    static std::vector<LiveProposalBinding> Bindings(const LiveScriptProfile& profile,
        const std::vector<std::unique_ptr<LiveProposalTarget>>& targets);
    /** @brief Requires exactly one own-pack float32 declaration, even if another pack's slot exists in the shared store. */
    static void RequireSlot(const LoadedBuildPack& pack, std::string_view slotId);
    /** @brief Resolves exactly one own-pack persistent declaration and rejects pending recovery before any target is created. */
    static std::unique_ptr<PersistentIniSetting> RequireSetting(const LoadedBuildPack& pack,
        std::string_view settingId, const FileWriteRouteResolver& resolver);
};
}
