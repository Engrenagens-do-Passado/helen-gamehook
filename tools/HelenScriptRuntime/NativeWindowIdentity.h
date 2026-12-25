#pragma once
#include <windows.h>

namespace helen::script {
/** @brief Native-only process/thread window identity; caller must exclude destruction and HWND reuse throughout a display transaction. */
class NativeWindowIdentity final {
private:
    /** @brief Only the native window's verified creator thread may reuse this observation. */
    const DWORD Thread;
public:
    /** @brief Explicit engine-sourced window; never selected through enumeration or worker data. */
    const HWND Window;
    /** @brief Requires an existing window owned by this process and current thread without altering it. */
    static NativeWindowIdentity Capture(HWND window);
    /** @brief Revalidates the same window's existence/process/thread on its captured owner; no waits, messages or mutations occur. */
    void RequireCurrent() const;
private:
    /** @brief Retains already verified nonnull window and thread identity; no window ownership is transferred. */
    NativeWindowIdentity(HWND window, DWORD thread);
    /** @brief Rejects absent, destroyed, foreign-process or foreign-thread windows; does not infer engine ownership. */
    static void Require(HWND window, DWORD thread);
};
}
