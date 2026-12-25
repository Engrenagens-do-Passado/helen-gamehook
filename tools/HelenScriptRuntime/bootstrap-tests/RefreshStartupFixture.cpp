#include "../X86RefreshStartupHook.h"
#include "../X86RefreshStartupPlan.h"
#include "../X86RefreshInvocation.h"
#include "../X86ViewportRefresh.h"
#include <HelenHook/EntryPointBootstrap.h>
#include <HelenHook/ExecutableFingerprint.h>
#include <array>
#include <cstring>
#include <cstdio>
#include <stdexcept>

namespace {
/** @brief Records successful checks only after the real startup callback completes. */
bool Verified = false;
/** @brief Locates the owned exported section without invoking it. */
const unsigned char* Site() {
    const auto site = reinterpret_cast<const unsigned char*>(GetProcAddress(GetModuleHandleW(nullptr), "HelenRefreshSite"));
    if (!site) { throw std::runtime_error("Owned refresh site missing"); }
    return site;
}
/** @brief Builds a native descriptor from the host's owned code section, not a worker message. */
helen::script::X86RefreshDefinition Definition() {
    const auto rva = reinterpret_cast<std::uintptr_t>(Site()) - reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
#if defined(REFRESH_EXPECT_CODE_REJECTION)
    const std::string expected = "85c00f8407000000";
    const std::uintptr_t skip = rva + 15;
#else
    const std::string expected = "85c00f8406000000";
    const std::uintptr_t skip = rva + 14;
#endif
    using ReturnQuery = const void* (__cdecl*)();
    const auto query = reinterpret_cast<ReturnQuery>(GetProcAddress(GetModuleHandleW(nullptr), "HelenRefreshReturn"));
    if (!query || !query()) { throw std::runtime_error("Owned refresh return missing"); }
    const auto returnRva = reinterpret_cast<std::uintptr_t>(query()) - reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    return helen::script::X86RefreshDefinition::Parse("{\"site\":{\"rva\":" + std::to_string(rva) +
        ",\"expectedBytes\":\"" + expected + "\"},\"skipRva\":" + std::to_string(skip) + ",\"rebuildRva\":" + std::to_string(rva+8) +
        ",\"deviceOffset\":16,\"returnRvas\":[" + std::to_string(returnRva) + "],\"frameOffsets\":[4,12]}");
}
/** @brief Creates fixture-only compatibility data from its own image, outside loader lock. */
helen::BuildMatchDefinition Match() {
    std::array<wchar_t,32768> path{};
    const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (!length || length >= path.size()) { throw std::runtime_error("Owned image path unavailable"); }
    const auto actual = helen::ExecutableFingerprint::FromPath(path.data());
    helen::BuildMatchDefinition match;
    match.ExecutableName = actual.FileName;
    match.FileSize = actual.FileSize;
    match.Sha256 = actual.Sha256;
    return match;
}
/** @brief Exercises one real entry-window installation or exact-build refusal; all failures remain visible to the host. */
bool __cdecl Initialize() noexcept {
    try {
        const auto definition = Definition();
        auto match = Match();
        const std::array<unsigned char,8> original{0x85,0xC0,0x0F,0x84,6,0,0,0};
        if (std::memcmp(Site(), original.data(), original.size()) != 0) { return false; }
        bool initiallyAbsent = false;
        try { helen::script::X86RefreshStartupHook::RequireInstalled(definition); } catch (const std::logic_error&) { initiallyAbsent = true; }
        if (!initiallyAbsent) { return false; }
#if defined(REFRESH_EXPECT_REJECTION)
        match.Sha256[0] = match.Sha256[0] == '0' ? '1' : '0';
#endif
#if defined(REFRESH_EXPECT_REJECTION) || defined(REFRESH_EXPECT_CODE_REJECTION)
        bool refused = false;
        try { helen::script::X86RefreshStartupPlan(match,definition).Install(); } catch (const std::runtime_error&) { refused = true; }
        bool remainsAbsent = false;
        try { helen::script::X86RefreshStartupHook::RequireInstalled(definition); } catch (const std::logic_error&) { remainsAbsent = true; }
        bool retryRefused = false;
        try { helen::script::X86RefreshStartupHook::Install(definition, Match()); } catch (const std::logic_error&) { retryRefused = true; }
        Verified = refused && remainsAbsent && retryRefused && std::memcmp(Site(), original.data(), original.size()) == 0;
#else
        helen::script::X86RefreshStartupPlan(match,definition).Install();
        helen::script::X86RefreshStartupHook::RequireInstalled(definition);
        bool duplicate = false;
        try { helen::script::X86RefreshStartupHook::Install(definition, match); } catch (const std::logic_error&) { duplicate = true; }
        MEMORY_BASIC_INFORMATION region{};
        const auto site = Site();
        std::uint32_t displacement = 0;
        std::memcpy(&displacement, site+1, sizeof(displacement));
        const auto target = reinterpret_cast<std::uintptr_t>(site) + 5 + displacement;
        MEMORY_BASIC_INFORMATION destination{};
        Verified = duplicate && site[0] == 0xE9 && site[5] == 0x90 && site[6] == 0x90 && site[7] == 0x90 &&
            VirtualQuery(site, &region, sizeof(region)) == sizeof(region) && region.Protect == PAGE_EXECUTE_READ &&
            VirtualQuery(reinterpret_cast<const void*>(target), &destination, sizeof(destination)) == sizeof(destination) &&
            destination.Type == MEM_IMAGE && destination.Protect == PAGE_EXECUTE_READ && destination.AllocationBase != GetModuleHandleW(nullptr);
#endif
        return Verified;
    } catch (const std::exception& error) { std::fprintf(stderr, "Refresh startup fixture: %s\n", error.what()); return false; }
}
}
/** @brief Arms only a static process-load handoff; actual installer work occurs outside loader lock. */
BOOL WINAPI DllMain(HMODULE module, DWORD reason, void* reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        SetErrorMode(0x8003);
        DisableThreadLibraryCalls(module);
        (void)helen::EntryPointBootstrap::Arm(Initialize, reserved);
    }
    return TRUE;
}
/** @brief Requires successful startup and rejection of a later installation attempt without touching the retained site. */
extern "C" __declspec(dllexport) int __cdecl HelenRefreshStartupResult() {
    if (!Verified || !helen::EntryPointBootstrap::HasSucceeded()) { return 0; }
    try { helen::script::X86RefreshStartupHook::Install(Definition(), Match()); }
    catch (const std::logic_error&) { return 1; }
    catch (...) { return 0; }
    return 0;
}
#pragma comment(linker, "/EXPORT:HelenRefreshStartupResult=_HelenRefreshStartupResult")
/** @brief Exercises the real installed operation after CRT startup; returns refusal without disguising a native call as success. */
extern "C" __declspec(dllexport) int __cdecl HelenRefreshInvoke(void* renderer, unsigned width, unsigned device) {
    try {
        const auto entry = reinterpret_cast<std::uintptr_t>(GetProcAddress(GetModuleHandleW(nullptr), "HelenRefreshResize"));
        const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
        if (!entry) { return 0; }
        const auto resize = helen::script::MainImageCodeBinding::Parse("{\"rva\":" + std::to_string(entry-base) + ",\"expectedBytes\":\"558bec\"}");
        helen::script::X86RefreshInvocation::Invoke(Definition(), resize, renderer, reinterpret_cast<std::uintptr_t>(renderer), device, width, 48, 0);
        return 1;
    } catch (const std::exception&) { return 0; }
}
#pragma comment(linker, "/EXPORT:HelenRefreshInvoke=_HelenRefreshInvoke")
/** @brief Fixture-only composed operation; all descriptors identify owned host data and are never a shipped worker capability. */
extern "C" __declspec(dllexport) int __cdecl HelenRefreshDisplay(const char* thread, const char* type, const char* owner, const char* renderer) {
    try {
        using namespace helen::script;
        const auto authority = MainImageThreadBinding::Parse(thread);
        const auto layout = Int32PayloadLayout::Parse(R"({"byteSize":32,"fields":[{"id":0,"offset":8,"writable":false},{"id":1,"offset":12,"writable":false},{"id":2,"offset":16,"writable":false},{"id":3,"offset":20,"writable":false},{"id":4,"offset":24,"writable":false},{"id":5,"offset":28,"writable":false}]})");
        const X86WindowObjectBinding window(X86SingleObjectBinding::Parse(owner,authority),X86VtableBinding::Parse(type),layout,3);
        const auto viewportBinding = X86ViewportBinding::Parse(window,X86VtableBinding::Parse(type),
            R"({"secondaryOffset":4,"widthField":0,"heightField":1,"flagsField":2,"fullscreenMask":1,"childField":4,"busyField":5})");
        const auto rendererBinding = X86RendererBinding::Parse(renderer,authority);
        const auto entry = reinterpret_cast<std::uintptr_t>(GetProcAddress(GetModuleHandleW(nullptr), "HelenRefreshResize"));
        const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
        if (!entry) { throw std::runtime_error("Owned resize entry missing"); }
        const auto resize = MainImageCodeBinding::Parse("{\"rva\":" + std::to_string(entry-base) + ",\"expectedBytes\":\"558bec\"}");
        const X86ViewportRefresh refresh(viewportBinding,rendererBinding,Definition(),resize,authority);
        const auto viewport = viewportBinding.Capture();
        const auto device = rendererBinding.CaptureForViewport(viewportBinding,viewport);
        refresh.RequireReady(viewport,device);
        refresh.Invoke(viewport,device);
        // The owned fixture performs synchronous Reset with no rendering worker.
        // Real engine integration must supply its required flush before this readback.
        refresh.VerifyDisplay(viewport,device);
        return 1;
    } catch (const std::exception& error) { std::fprintf(stderr,"Composed refresh: %s\n",error.what()); return 0; }
}
#pragma comment(linker, "/EXPORT:HelenRefreshDisplay=_HelenRefreshDisplay")
