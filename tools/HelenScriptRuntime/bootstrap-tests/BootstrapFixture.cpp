#include <HelenHook/EntryPointBootstrap.h>
#include "NativeHandle.h"
#include <array>
#include <cstring>

namespace {
/** @brief True only while this fixture's process-attach callback is executing. */
bool InAttach = false;
/** @brief Counts initialization callbacks on the startup thread; must be exactly one before host CRT initialization. */
unsigned InitializationCount = 0;
/** @brief Original entry bytes captured before arming, used to verify restoration before callback work. */
std::array<unsigned char, 5> OriginalEntry{};
/** @brief Primary executable entry address used only for the fixture's restoration assertion. */
const unsigned char* Entry = nullptr;
/** @brief Records whether a second arming attempt was refused without disturbing the first handoff. */
bool DuplicateRefused = false;
/** @brief Records the observed worker-thread completion, independently of the intentionally failed callback case. */
bool LoaderReleased = false;
/** @brief Returns a recognizable status only after Windows has delivered the worker's DLL thread notifications. */
DWORD WINAPI ProveLoaderReleased(void*) { return 37; }
/** @brief Proves initialization occurs after attach and permits a different thread to enter user code without loader-lock deadlock. */
bool __cdecl Initialize() noexcept {
    ++InitializationCount;
    if (InAttach || !helen::EntryPointBootstrap::IsInitializingOnCurrentThread() || !Entry ||
        std::memcmp(Entry, OriginalEntry.data(), OriginalEntry.size()) != 0) { return false; }
    helen::sandbox::NativeHandle thread(CreateThread(nullptr, 0, ProveLoaderReleased, nullptr, 0, nullptr));
    if (!thread.Get() || WaitForSingleObject(thread.Get(), 2000) != WAIT_OBJECT_0) { return false; }
    DWORD result = 0;
    const bool released = GetExitCodeThread(thread.Get(), &result) && result == 37;
    LoaderReleased = released;
#if defined(BOOTSTRAP_EXPECT_FAILURE)
    return released && false;
#else
    return released;
#endif
}
}

/** @brief Captures a static-load handoff without running initialization inside the DLL notification. */
BOOL WINAPI DllMain(HMODULE module, DWORD reason, void* reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        InAttach = true;
        const auto* base = reinterpret_cast<const unsigned char*>(GetModuleHandleW(nullptr));
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(base + dos->e_lfanew);
        Entry = base + nt->OptionalHeader.AddressOfEntryPoint;
        std::memcpy(OriginalEntry.data(), Entry, OriginalEntry.size());
        (void)helen::EntryPointBootstrap::Arm(Initialize, reserved);
        DuplicateRefused = !helen::EntryPointBootstrap::Arm(Initialize, reserved);
        InAttach = false;
    }
    return TRUE;
}

/** @brief Exposes whether the actual entry handoff completed exactly once before the host began executing. */
extern "C" __declspec(dllexport) int __cdecl HelenQueryEntryBootstrap() {
    if (helen::EntryPointBootstrap::IsInitializingOnCurrentThread()) { return 0; }
#if defined(BOOTSTRAP_EXPECT_FAILURE)
    return !helen::EntryPointBootstrap::HasSucceeded() && InitializationCount == 1 && DuplicateRefused && LoaderReleased ? 1 : 0;
#else
    return helen::EntryPointBootstrap::HasSucceeded() && InitializationCount == 1 && DuplicateRefused && LoaderReleased ? 1 : 0;
#endif
}
#pragma comment(linker, "/EXPORT:HelenQueryEntryBootstrap=_HelenQueryEntryBootstrap")
