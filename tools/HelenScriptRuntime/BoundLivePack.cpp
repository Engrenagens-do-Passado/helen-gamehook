#include "BoundLivePack.h"
#include "SessionRouteAdmission.h"
#include "LiveScalarTarget.h"
#include "LiveIniTarget.h"
#include "LivePersistentScalarTarget.h"
#include "PersistentRecoveryRecord.h"
#include "PersistentSettingAdmission.h"
#include "PreparedLiveHost.h"
#include <HelenHook/FileWriteRouteResolver.h>
#include <HelenHook/RuntimeValueStore.h>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace helen::script {
std::unique_ptr<BoundLivePack> BoundLivePack::Create(const LiveScriptProfile& profile, const LoadedBuildPack& pack,
    RuntimeValueStore& values, const FileWriteRouteResolver& resolver, FileWriteRoutingService* routing,
    std::vector<std::unique_ptr<ApprovedOwnerTransaction>> ownerTransactions) {
    RequireProfileOwnership(profile, pack);
    ValidateOwnerTransactions(profile, ownerTransactions);
    if (profile.Menu) {
        if (!pack.Build.ExternalInterface || pack.Build.ExternalInterface->Id != profile.Menu->InterfaceId) {
            throw std::invalid_argument("Live menu approval requires its own pack's matching interface descriptor");
        }
        for (const LiveMenuBinding& binding : profile.Menu->Bindings) {
            if (binding.Kind == LiveMenuBinding::Operation::ReadScalar) {
                RequireSlot(pack, binding.Target.value());
                const std::optional<double> scalar = values.TryGetDouble(binding.Target.value());
                if (!scalar || !std::isfinite(*scalar)) {
                    throw std::invalid_argument("Live menu read requires an initialized finite own-pack scalar");
                }
            } else if (LiveMenuBinding::UsesOwnerRecipe(binding.Kind)) {
                std::size_t matches=0;
                for (const auto& transaction : ownerTransactions) {
                    if (transaction->Recipe==binding.Target) {
                        if (binding.Kind==LiveMenuBinding::Operation::ReadOwnerState) { transaction->RequireReadField(binding.Field.value()); }
                        else { transaction->RequireCatalog(binding.Field.value()); }
                        ++matches;
                    }
                }
                if (matches!=1) { throw std::invalid_argument("Menu native read has no unique owned recipe reader"); }
            }
        }
    }
    std::vector<std::unique_ptr<SessionIniOverlay>> overlays;
    std::vector<std::unique_ptr<PersistentIniSetting>> settings;
    std::vector<std::unique_ptr<LiveProposalTarget>> targets;
    std::vector<std::reference_wrapper<ApprovedOwnerTransaction>> ownerBindings;
    std::vector<std::unique_ptr<PersistentScalarInitialization>> initializers;
    for (const LiveEventProfile& event : profile.Events) {
        if (const auto* scalar = std::get_if<LiveScalarGrant>(&event.Target)) {
            RequireSlot(pack, scalar->Slot);
            targets.push_back(std::make_unique<LiveScalarTarget>(values, scalar->Slot, scalar->Minimum, scalar->Maximum));
        } else if (const auto* iniGrant = std::get_if<LiveIniGrant>(&event.Target)) {
            const LiveIniGrant& ini = *iniGrant;
            if (!routing) { throw std::invalid_argument("Live INI grant requires an initialized native routing owner"); }
            const std::filesystem::path original = SessionRouteAdmission::Require(pack, ini, resolver, *routing);
            auto overlay = std::make_unique<SessionIniOverlay>(*routing, original);
            (void)overlay->RequirePath();
            targets.push_back(std::make_unique<LiveIniTarget>(*overlay, ini.Fields, ini.AllowedMask));
            overlays.push_back(std::move(overlay));
        } else if (const auto* owner = std::get_if<LiveOwnerGrant>(&event.Target)) {
            for (auto& transaction : ownerTransactions) {
                if (transaction && transaction->Recipe == owner->Recipe) {
                    ownerBindings.push_back(*transaction);
                    targets.push_back(std::move(transaction));
                    break;
                }
            }
        } else {
            const LivePersistentScalarGrant& grant = std::get<LivePersistentScalarGrant>(event.Target);
            if (!routing) { throw std::invalid_argument("Persistent grant requires an initialized native routing owner"); }
            RequireSlot(pack, grant.Slot);
            auto setting = RequireSetting(pack, grant.Setting, resolver);
            targets.push_back(std::make_unique<LivePersistentScalarTarget>(*setting, *routing, values, grant.Slot,
                grant.Minimum, grant.Maximum, grant.ScalarMinimum, grant.ScalarMaximum));
            settings.push_back(std::move(setting));
        }
        if (event.Initialization) {
            auto setting = RequireSetting(pack, event.Initialization->Setting, resolver);
            initializers.push_back(std::make_unique<PersistentScalarInitialization>(*setting, *targets.back(), event.Contract));
            settings.push_back(std::move(setting));
        }
    }
    return std::unique_ptr<BoundLivePack>(new BoundLivePack(profile, std::move(overlays), std::move(settings), std::move(targets), std::move(initializers), std::move(ownerBindings)));
}
BoundLivePack::BoundLivePack(const LiveScriptProfile& profile, std::vector<std::unique_ptr<SessionIniOverlay>> overlays,
    std::vector<std::unique_ptr<PersistentIniSetting>> settings, std::vector<std::unique_ptr<LiveProposalTarget>> targets,
    std::vector<std::unique_ptr<PersistentScalarInitialization>> initializers,
    std::vector<std::reference_wrapper<ApprovedOwnerTransaction>> ownerTransactions)
    : Profile(profile), Overlays(std::move(overlays)), Settings(std::move(settings)), Targets(std::move(targets)),
      OwnerTransactions(std::move(ownerTransactions)), Initializers(std::move(initializers)), Router(Bindings(Profile, Targets)) {}
std::size_t BoundLivePack::PumpOwnerTransactions() {
    std::size_t executed = 0;
    for (ApprovedOwnerTransaction& transaction : OwnerTransactions) { if (transaction.Pump()) { ++executed; } }
    return executed;
}
double BoundLivePack::ReadOwnerField(std::string_view recipe,std::uint32_t field) const {
    for (const ApprovedOwnerTransaction& transaction : OwnerTransactions) {
        if (transaction.Recipe==recipe) { return transaction.ReadField(field); }
    }
    throw std::invalid_argument("Native read recipe does not belong to this bound profile");
}
void BoundLivePack::RequireProfileOwnership(const LiveScriptProfile& profile, const LoadedBuildPack& pack) {
    if (profile.PackId != pack.Pack.Id || profile.BuildId != pack.Build.Id ||
        pack.Build.LiveScriptIds.size() != 1 || pack.Build.LiveScriptIds[0] != profile.Id || !pack.Build.StartupScriptIds.empty()) {
        throw std::invalid_argument("Live approval does not belong to the requesting pack/build/lifecycle");
    }
}
std::size_t BoundLivePack::CaptureOwnerCatalog(std::string_view recipe,std::uint32_t catalog) {
    for (ApprovedOwnerTransaction& transaction : OwnerTransactions) {
        if (transaction.Recipe==recipe) { return transaction.CaptureCatalog(catalog); }
    }
    throw std::invalid_argument("Native catalog recipe does not belong to this bound profile");
}
double BoundLivePack::ReadOwnerCatalogValue(std::string_view recipe,std::uint32_t catalog,std::uint32_t index) const {
    for (const ApprovedOwnerTransaction& transaction : OwnerTransactions) {
        if (transaction.Recipe==recipe) { return transaction.ReadCatalogValue(catalog,index); }
    }
    throw std::invalid_argument("Native catalog recipe does not belong to this bound profile");
}
void BoundLivePack::ValidateOwnerTransactions(const LiveScriptProfile& profile,
    const std::vector<std::unique_ptr<ApprovedOwnerTransaction>>& transactions) {
    if (transactions.size() > 32) { throw std::invalid_argument("Too many native transaction registrations"); }
    for (const auto& transaction : transactions) {
        if (!transaction || transaction->PackId != profile.PackId || transaction->BuildId != profile.BuildId) {
            throw std::invalid_argument("Native transaction registration is absent or belongs to another pack/build");
        }
        std::size_t matches = 0;
        for (const LiveEventProfile& event : profile.Events) {
            const auto* grant = std::get_if<LiveOwnerGrant>(&event.Target);
            if (grant && grant->Recipe == transaction->Recipe) { ++matches; }
        }
        if (matches != 1) { throw std::invalid_argument("Native transaction registration is unused or shared by multiple events"); }
    }
    for (const LiveEventProfile& event : profile.Events) {
        const auto* grant = std::get_if<LiveOwnerGrant>(&event.Target);
        if (!grant) { continue; }
        std::size_t matches = 0;
        for (const auto& transaction : transactions) { if (transaction->Recipe == grant->Recipe) { ++matches; } }
        if (matches != 1) { throw std::invalid_argument("Owner event requires exactly one native recipe registration"); }
    }
}
void BoundLivePack::Initialize(PreparedLiveHost& host) {
    for (const auto& initializer : Initializers) {
        try {
            const auto input = initializer->Begin();
            const auto result = host.Dispatch(initializer->EventId(), input);
            initializer->Apply(result);
        } catch (...) { initializer->Cancel(); throw; }
    }
}
std::vector<LiveProposalBinding> BoundLivePack::Bindings(const LiveScriptProfile& profile,
    const std::vector<std::unique_ptr<LiveProposalTarget>>& targets) {
    if (profile.Events.size() != targets.size()) { throw std::logic_error("Bound live operation ownership is incomplete"); }
    std::vector<LiveProposalBinding> bindings;
    for (std::size_t index = 0; index < targets.size(); ++index) {
        if (!targets[index]) { throw std::logic_error("Bound live operation owner is absent"); }
        bindings.push_back({profile.Events[index].Contract.Id(), *targets[index]});
    }
    return bindings;
}
void BoundLivePack::RequireSlot(const LoadedBuildPack& pack, std::string_view slotId) {
    std::size_t matches = 0;
    for (const RuntimeSlotDefinition& slot : pack.Build.RuntimeSlots) {
        if (slot.Id == slotId) {
            if (slot.Type != "float32") { throw std::invalid_argument("Live scalar grant does not refer to a float32 declaration"); }
            ++matches;
        }
    }
    if (matches != 1) { throw std::invalid_argument("Live scalar grant requires exactly one own-pack slot declaration"); }
}
std::unique_ptr<PersistentIniSetting> BoundLivePack::RequireSetting(const LoadedBuildPack& pack,
    std::string_view settingId, const FileWriteRouteResolver& resolver) {
    const PersistentIniSettingDefinition* selected = nullptr;
    for (const PersistentIniSettingDefinition& definition : pack.Build.PersistentIniSettings) {
        if (definition.Id != settingId) { continue; }
        if (selected) { throw std::invalid_argument("Persistent grant has duplicate own-pack setting declarations"); }
        selected = &definition;
    }
    if (!selected) { throw std::invalid_argument("Persistent grant has no own-pack setting declaration"); }
    std::vector<std::filesystem::path> paths = PersistentSettingAdmission::Resolve(*selected, resolver);
    auto setting = std::make_unique<PersistentIniSetting>(std::move(paths), selected->Section, selected->Key);
    (void)setting->Capture();
    return setting;
}
LiveProposalTarget& BoundLivePack::Target() noexcept { return Router; }
std::vector<LiveEventContract> BoundLivePack::Contracts() const {
    std::vector<LiveEventContract> contracts;
    for (const LiveEventProfile& event : Profile.Events) { contracts.push_back(event.Contract); }
    return contracts;
}
const LiveEventProfile* BoundLivePack::FindEvent(std::string_view name) const noexcept {
    for (const LiveEventProfile& event : Profile.Events) {
        if (event.Name == name && !event.Initialization) { return &event; }
    }
    return nullptr;
}
}
