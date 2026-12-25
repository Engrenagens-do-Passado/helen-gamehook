#include "LiveScriptRuntime.h"
#include "../tools/HelenScriptRuntime/PersistentSettingAdmission.h"
#include "../tools/HelenScriptRuntime/X86GraphicsTransactionFactory.h"
#include <HelenHook/BuildHookInstaller.h>
#include <HelenHook/ActivePackSet.h>
#include <HelenHook/EntryPointBootstrap.h>
#include <stdexcept>

namespace helen {
std::atomic<LiveScriptRuntime*> LiveScriptRuntime::Published{nullptr};
std::unique_ptr<LiveScriptRuntime> LiveScriptRuntime::Create(const RuntimeLayout& layout, const ActivePackSet& packs, RuntimeValueStore& values,
    const FileWriteRouteResolver& resolver, FileWriteRoutingService* routing) {
    static_assert(std::atomic<LiveScriptRuntime*>::is_always_lock_free);
    if (!EntryPointBootstrap::IsInitializingOnCurrentThread()) {
        throw std::logic_error("Live scripts require the unpublished process-entry initialization thread");
    }
    if (packs.LiveScriptIds.empty() || packs.LiveScriptIds.size() + packs.StartupScriptIds.size() > 8) {
        throw std::invalid_argument("Live runtime requires a nonempty approved worker budget");
    }
    SessionMap sessions;
    std::unique_ptr<script::X86GraphicsTransactionFactory> graphicsFactory;
    if (routing) { graphicsFactory=std::make_unique<script::X86GraphicsTransactionFactory>(resolver,*routing); }
    script::PersistentSettingAdmission::ValidateClaims(packs.LoadedPacks, resolver);
    for (const LoadedBuildPack& pack : packs.LoadedPacks) {
        if (pack.Build.LiveScriptIds.empty()) { continue; }
        auto prepared = script::PreparedLivePack::Create(layout, pack, values, resolver, routing,graphicsFactory.get());
        for (const HookDefinition& hook : pack.Build.Hooks) {
            if (hook.RequiredLiveInterface && (!prepared->MenuApproval() ||
                prepared->MenuApproval()->InterfaceId != *hook.RequiredLiveInterface)) {
                throw std::invalid_argument("Hook requires independently approved live menu ownership");
            }
        }
        if (!sessions.emplace(pack.Build.LiveScriptIds[0], std::move(prepared)).second) {
            throw std::invalid_argument("Live runtime has duplicate profile ownership");
        }
    }
    if (sessions.size() != packs.LiveScriptIds.size()) { throw std::invalid_argument("Live runtime profile ownership count differs from active selection"); }
    auto startup=graphicsFactory ? graphicsFactory->TakeStartup() : nullptr;
    return std::unique_ptr<LiveScriptRuntime>(new LiveScriptRuntime(std::move(sessions), packs.ExternalInterface,std::move(startup)));
}
LiveScriptRuntime::LiveScriptRuntime(SessionMap sessions, std::shared_ptr<const X86ExternalInterfaceDefinition> interfaceDefinition,
    std::unique_ptr<script::X86RefreshStartupPlan> graphicsStartup)
    : Producer(GetCurrentThreadId()), Sessions(std::move(sessions)), GraphicsStartup(std::move(graphicsStartup)),
      Interface(std::move(interfaceDefinition)), MenuOwners(BuildMenuOwners(Sessions)) {}
LiveScriptRuntime::MenuMap LiveScriptRuntime::BuildMenuOwners(const SessionMap& sessions) {
    MenuMap owners;
    for (const auto& entry : sessions) {
        const script::LiveMenuProfile* menu = entry.second->MenuApproval();
        if (!menu) { continue; }
        for (const script::LiveMenuBinding& binding : menu->Bindings) {
            if (!owners.emplace(binding.Name, entry.second.get()).second) {
                throw std::invalid_argument("Live profiles claim the same menu callback: " + binding.Name);
            }
        }
    }
    return owners;
}
void LiveScriptRuntime::Start() {
    if (!IsProducer()) { throw std::logic_error("Live activation requires the trusted entry thread"); }
    for (const auto& entry : Sessions) { entry.second->Start(); }
}
void LiveScriptRuntime::Publish(const BuildHookInstaller& installedHooks) {
    if (!IsProducer()) { throw std::logic_error("Live publication requires the trusted entry thread"); }
    for (const auto& entry : Sessions) {
        if (entry.second->State() != script::LiveSupervisorState::Ready) { throw std::logic_error("Live publication requires every worker ready"); }
    }
    if (GraphicsStartup) {
        installedHooks.RequireUnclaimedRange(GraphicsStartup->Definition.Site.Resolve(),8);
        GraphicsStartup->Install();
    }
    LiveScriptRuntime* expected = nullptr;
    if (!Published.compare_exchange_strong(expected, this, std::memory_order_release, std::memory_order_relaxed)) {
        throw std::logic_error("Live runtime publication is one-shot");
    }
}
LiveScriptRuntime* LiveScriptRuntime::Current() noexcept { return Published.load(std::memory_order_acquire); }
bool LiveScriptRuntime::IsProducer() const noexcept { return GetCurrentThreadId() == Producer; }
script::PreparedLivePack* LiveScriptRuntime::FindMenu(std::string_view name) const noexcept {
    const auto found = MenuOwners.find(name);
    return found == MenuOwners.end() ? nullptr : found->second;
}
const X86ExternalInterfaceDefinition* LiveScriptRuntime::MenuInterface() const noexcept { return Interface.get(); }
script::PreparedLivePack* LiveScriptRuntime::Find(std::string_view profile) noexcept {
    if (!IsProducer()) { return nullptr; }
    const auto found = Sessions.find(profile);
    return found == Sessions.end() ? nullptr : found->second.get();
}
}
