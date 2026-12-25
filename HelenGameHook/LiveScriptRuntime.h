#pragma once
#include "PreparedLivePack.h"
#include "X86RefreshStartupPlan.h"
#include <atomic>
#include <map>

namespace helen {
class ActivePackSet;
class BuildHookInstaller;
/** @brief Owns entry-thread prepared sessions and exposes only preapproved native callback authority. */
class LiveScriptRuntime final {
private:
    /** @brief Published once after complete DLL initialization; retained until process termination, never exchanged during callbacks. */
    static std::atomic<LiveScriptRuntime*> Published;
    /** @brief Transparent bounded lookup retains one prepared session per approved profile identifier. */
    using SessionMap = std::map<std::string, std::unique_ptr<script::PreparedLivePack>, std::less<>>;
    /** @brief Trusted entry handoff thread, not inferred from whichever callback happens first. */
    const DWORD Producer;
    /** @brief Immutable profile lookup owns all session dependencies and joins workers on unpublished rollback. */
    SessionMap Sessions;
    /** @brief Optional immutable native startup requirement transferred out of construction before its temporary resolver disappears. */
    const std::unique_ptr<script::X86RefreshStartupPlan> GraphicsStartup;
    /** @brief Optional shared immutable interface agreed by enabled packs before any callback can be published. */
    const std::shared_ptr<const X86ExternalInterfaceDefinition> Interface;
    /** @brief Exact callback names borrow sessions owned above; immutable after construction and safe for ownership lookup on any thread. */
    using MenuMap = std::map<std::string, script::PreparedLivePack*, std::less<>>;
    /** @brief Unique preactivation callback ownership; its borrowed pointers never outlive Sessions. */
    const MenuMap MenuOwners;
public:
    /** @brief Requires the entry handoff and prepares every requested profile before any worker is started. */
    static std::unique_ptr<LiveScriptRuntime> Create(const RuntimeLayout& layout, const ActivePackSet& packs, RuntimeValueStore& values,
        const FileWriteRouteResolver& resolver, FileWriteRoutingService* routing);
    /** @brief Active workers and callback storage have one owner and cannot be copied. */
    LiveScriptRuntime(const LiveScriptRuntime&) = delete;
    /** @brief Prevents replacing live dependencies after native publication. */
    LiveScriptRuntime& operator=(const LiveScriptRuntime&) = delete;
    /** @brief Starts prepared workers outside loader lock, before publishing any callback pointer. */
    void Start();
    /** @brief Publishes a fully initialized process-lifetime owner; rejects duplicate publication. */
    void Publish(const BuildHookInstaller& installedHooks);
    /** @brief Reads the published immutable owner without acquiring the DLL initialization mutex. */
    static LiveScriptRuntime* Current() noexcept;
    /** @brief Returns a prepared session only for an approved name on the trusted producer thread. */
    script::PreparedLivePack* Find(std::string_view profile) noexcept;
    /** @brief Determines producer ownership without touching any single-threaded session state. */
    bool IsProducer() const noexcept;
    /** @brief Finds only independently approved menu names without transferring producer-thread ownership. */
    script::PreparedLivePack* FindMenu(std::string_view name) const noexcept;
    /** @brief Borrows the selected native callback layout; absent means this runtime has no usable game-facing menu ABI. */
    const X86ExternalInterfaceDefinition* MenuInterface() const noexcept;
private:
    /** @brief Retains already validated sessions without file access or worker startup. */
    LiveScriptRuntime(SessionMap sessions, std::shared_ptr<const X86ExternalInterfaceDefinition> interfaceDefinition,
        std::unique_ptr<script::X86RefreshStartupPlan> graphicsStartup);
    /** @brief Rejects duplicate callback claims across profiles before any worker starts or native pointer is published. */
    static MenuMap BuildMenuOwners(const SessionMap& sessions);
};
}
