#include "X86RefreshStartupHook.h"
#include "X86RefreshDecisionBridge.h"
#include <HelenHook/EntryPointBootstrap.h>
#include <HelenHook/ExecutableFingerprint.h>
#include <HelenHook/MemoryPatch.h>
#include <HelenHook/ProcessModulePin.h>
#include <array>
#include <atomic>
#include <cstring>
#include <stdexcept>

namespace {
/** @brief One startup attempt only; a failed mutation or preparation is not retried. */
std::atomic<bool> Attempted{false};
/** @brief Published only after original protections are restored and the splice is permanently committed. */
std::atomic<bool> Installed{false};
}
namespace helen::script {
void X86RefreshStartupHook::RequireExecutable(const BuildMatchDefinition& match) {
    if (match.ExecutableName.empty() || match.FileSize == 0 || match.Sha256.size() != 64 ||
        match.Sha256.find_first_not_of("0123456789abcdef") != std::string::npos) {
        throw std::invalid_argument("Refresh hook requires an exact executable match");
    }
    std::array<wchar_t,32768> path{};
    const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (!length || length >= path.size()) { throw std::runtime_error("Refresh executable path unavailable"); }
    const ExecutableFingerprint actual = ExecutableFingerprint::FromPath(path.data());
    if (_stricmp(actual.FileName.c_str(), match.ExecutableName.c_str()) != 0 ||
        actual.FileSize != match.FileSize || actual.Sha256 != match.Sha256) {
        throw std::runtime_error("Refresh hook executable fingerprint differs from the approved build");
    }
}
void X86RefreshStartupHook::Install(const X86RefreshDefinition& definition, const BuildMatchDefinition& match) {
    static_assert(sizeof(void*) == 4, "Refresh startup splice requires x86");
    if (!EntryPointBootstrap::IsInitializingOnCurrentThread()) {
        throw std::logic_error("Refresh hook requires executable-entry initialization");
    }
    bool expected = false;
    if (!Attempted.compare_exchange_strong(expected, true)) { throw std::logic_error("Refresh installation already attempted"); }
    RequireExecutable(match);
    const std::uintptr_t site = definition.Site.Resolve();
    if (!ProcessModulePin::TryPin(reinterpret_cast<const void*>(&Install))) {
        throw std::runtime_error("Refresh installer module could not be pinned");
    }
    const std::uintptr_t bridge = X86RefreshDecisionBridge::Prepare(definition);
    if (!ProcessModulePin::TryPin(reinterpret_cast<const void*>(bridge))) {
        throw std::runtime_error("Refresh bridge module could not be pinned");
    }
    // Revalidate at the write boundary; the entry gate excludes host entry execution,
    // while enclosing pack admission must reject conflicting ownership of this site.
    if (!EntryPointBootstrap::IsInitializingOnCurrentThread() || definition.Site.Resolve() != site) {
        throw std::logic_error("Refresh startup authority changed before the splice");
    }
    std::array<std::uint8_t,8> jump{0xE9,0,0,0,0,0x90,0x90,0x90};
    const std::uint32_t displacement = static_cast<std::uint32_t>(bridge - site - 5);
    std::memcpy(jump.data()+1, &displacement, sizeof(displacement));
    MemoryPatch patch;
    if (!patch.Apply(reinterpret_cast<void*>(site), jump.data(), jump.size()).Completed) {
        if (patch.HasOwnership() && !patch.Restore().Completed) { AbortUnsafePatch(); }
        throw std::runtime_error("Refresh splice failed; original bytes restored");
    }
    if (!patch.Commit()) {
        if (patch.HasOwnership() && !patch.Restore().Completed) { AbortUnsafePatch(); }
        throw std::runtime_error("Refresh splice could not be committed");
    }
    Installed.store(true, std::memory_order_release);
}
void X86RefreshStartupHook::RequireInstalled(const X86RefreshDefinition& definition) {
    if (!Installed.load(std::memory_order_acquire)) { throw std::logic_error("Refresh startup hook is not installed"); }
    X86RefreshDecisionBridge::RequirePrepared(definition);
}
}
