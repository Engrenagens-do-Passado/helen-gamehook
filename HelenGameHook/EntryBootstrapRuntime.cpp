#include <HelenHook/EntryPointBootstrap.h>
#include <HelenHook/Log.h>
#include <exception>

/** @brief Existing initializer invoked only after the executable entry handoff restores original bytes. */
extern "C" BOOL __stdcall HelenInitialize();

namespace {
/** @brief Contains native initialization failures and preserves a terminal unsuccessful bootstrap without retries. */
bool __cdecl InitializeAfterLoader() noexcept {
    try { return HelenInitialize() == TRUE; }
    catch (const std::exception& error) { helen::Logf(L"[script-startup] initialization failed: %hs", error.what()); }
    catch (...) { helen::Log(L"[script-startup] initialization failed with an unknown native exception."); }
    return false;
}
}

/** @brief Arms the opt-in native entry handoff during static proxy attach; does not evaluate scripts or wait. */
extern "C" __declspec(dllexport) BOOL __stdcall HelenArmEntryBootstrap(const void* reserved) {
    return helen::EntryPointBootstrap::Arm(InitializeAfterLoader, reserved) ? TRUE : FALSE;
}
/** @brief Reports the one-shot result to proxy exports without retrying failed or unfinished initialization. */
extern "C" __declspec(dllexport) BOOL __stdcall HelenEntryBootstrapSucceeded() {
    return helen::EntryPointBootstrap::HasSucceeded() ? TRUE : FALSE;
}
#pragma comment(linker, "/EXPORT:HelenArmEntryBootstrap=_HelenArmEntryBootstrap@4")
#pragma comment(linker, "/EXPORT:HelenEntryBootstrapSucceeded=_HelenEntryBootstrapSucceeded@0")
