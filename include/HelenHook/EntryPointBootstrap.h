#pragma once
#include <windows.h>
#include <atomic>

namespace helen {
class MemoryPatch;
/** @brief Defers one x86 process-attach initialization until executable entry, outside DLL loader callbacks. */
class EntryPointBootstrap final {
public:
    /** @brief Native initialization callback; must contain its failures and never throw across the entry handoff. */
    using InitializeCallback = bool (__cdecl*)() noexcept;
    /** @brief Arms only during static process attach; never invokes the callback or waits under the loader lock. */
    static bool Arm(InitializeCallback initialize, const void* staticAttachReserved) noexcept;
    /** @brief Reports successful completion; failure and unarmed state never authorize dependent initialization. */
    static bool HasSucceeded() noexcept;
    /** @brief Grants script startup only on the current executable-entry initialization thread, never from DLL attach or late callers. */
    static bool IsInitializingOnCurrentThread() noexcept;
private:
    /** @brief One-way lifecycle; a failed arming or callback attempt is never retried. */
    enum class State {
        /** @brief No static-attach attempt has claimed the handoff. */
        Idle,
        /** @brief Entry bytes point to the handoff and must be restored before callback execution. */
        Armed,
        /** @brief Entry has been restored and the sole initialization callback is executing. */
        Running,
        /** @brief The sole callback completed successfully and later exports may use the runtime. */
        Succeeded,
        /** @brief Arming or initialization failed; later calls cannot retry it. */
        Failed
    };
    /** @brief Publishes the terminal callback result to later proxy calls without waiting. */
    static std::atomic<State> Phase;
    /** @brief Owns exactly five original entry bytes until they are restored before initialization. */
    static MemoryPatch Patch;
    /** @brief Original executable entry, required only after successful arming and never relocated. */
    static void* EntryAddress;
    /** @brief Required native callback after arming; never sourced from a pack or script. */
    static InitializeCallback Initialize;
    /** @brief Static-attach thread that must also execute the one-shot entry initialization. */
    static DWORD InitializationThread;
    /** @brief Validates the loaded primary x86 image and a readable executable five-byte entry span. */
    static void* FindEntry();
    /** @brief Preserves integer flags/registers and floating-point/SSE state around the native initialization call. */
    static void EntryThunk();
    /** @brief Restores original entry bytes first, then makes exactly one loader-free initialization attempt. */
    static void __cdecl Run() noexcept;
};
}
