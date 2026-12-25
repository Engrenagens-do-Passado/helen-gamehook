#include "../X86RefreshStartupHook.h"
#include <HelenHook/EntryPointBootstrap.h>
#include <HelenHook/ExecutableFingerprint.h>
#include <array>
#include <cstdio>
#include <stdexcept>

namespace {
/** @brief Resolves only an explicitly exported fixture-owned code address. */
std::uintptr_t Address(const char* name) {
    const auto address=GetProcAddress(GetModuleHandleW(nullptr),name);
    if (!address) { throw std::runtime_error("Missing graphics refresh fixture export"); }
    return reinterpret_cast<std::uintptr_t>(address);
}
/** @brief Installs the production refresh splice during the actual executable-entry initialization window. */
bool __cdecl Initialize() noexcept {
    try {
        const auto base=reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
        const auto site=Address("HelenGraphicsRefreshSite")-base;
        using ReturnQuery=const void* (__cdecl*)();
        const auto query=reinterpret_cast<ReturnQuery>(Address("HelenGraphicsRefreshReturn"));
        const auto returned=reinterpret_cast<std::uintptr_t>(query());
        if (!returned) { throw std::runtime_error("Missing graphics resize return address"); }
        const auto definition=helen::script::X86RefreshDefinition::Parse("{\"site\":{\"rva\":"+std::to_string(site)+
            ",\"expectedBytes\":\"85c00f8406000000\"},\"skipRva\":"+std::to_string(site+14)+",\"rebuildRva\":"+std::to_string(site+8)+
            ",\"deviceOffset\":16,\"returnRvas\":["+std::to_string(returned-base)+"],\"frameOffsets\":[4,16]}");
        std::array<wchar_t,32768> path{};
        const DWORD length=GetModuleFileNameW(nullptr,path.data(),static_cast<DWORD>(path.size()));
        if (!length || length>=path.size()) { throw std::runtime_error("Graphics fixture image path unavailable"); }
        const auto actual=helen::ExecutableFingerprint::FromPath(path.data());
        helen::BuildMatchDefinition match;
        match.ExecutableName=actual.FileName; match.FileSize=actual.FileSize; match.Sha256=actual.Sha256;
        helen::script::X86RefreshStartupHook::Install(definition,match);
        helen::script::X86RefreshStartupHook::RequireInstalled(definition);
        return true;
    } catch (const std::exception& error) {
        std::fprintf(stderr,"Graphics refresh startup: %s\n",error.what()); return false;
    }
}
}
/** @brief Static attachment only arms the entry handoff; no installer or engine operation executes under loader lock. */
BOOL WINAPI DllMain(HMODULE module,DWORD reason,void* reserved) {
    if (reason==DLL_PROCESS_ATTACH) {
        SetErrorMode(0x8003); DisableThreadLibraryCalls(module);
        return helen::EntryPointBootstrap::Arm(Initialize,reserved) ? TRUE : FALSE;
    }
    return TRUE;
}
/** @brief Forces a static import and confirms initialization finished before the fixture runs. */
extern "C" __declspec(dllexport) int __cdecl HelenGraphicsRefreshReady() {
    return helen::EntryPointBootstrap::HasSucceeded() ? 1 : 0;
}
