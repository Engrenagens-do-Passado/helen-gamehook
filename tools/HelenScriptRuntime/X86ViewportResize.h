#pragma once
#include "X86ViewportBinding.h"
#include "MainImageCodeBinding.h"
#include "MainImageThreadBinding.h"

namespace helen::script {
/** @brief Fixed native viewport resize ABI for actual size/mode changes; no arbitrary script calls, positioning, persistence or same-size-force fallback. */
class X86ViewportResize final {
private:
    /** @brief Required viewport ownership/type binding outlives this adapter and its observations. */
    const X86ViewportBinding& Viewport;
    /** @brief Approved exact resize entry, resolved again immediately before invocation. */
    const MainImageCodeBinding Entry;
    /** @brief Required initialized game-thread authority surrounding native execution. */
    const MainImageThreadBinding EngineThread;
public:
    /** @brief Retains native declarations without resolving code or accessing engine state; x86 only. */
    X86ViewportResize(const X86ViewportBinding& viewport, MainImageCodeBinding entry, MainImageThreadBinding engineThread);
    /** @brief Requires a changed positive target, unchanged valid viewport, correct thread and approved code; target device capabilities remain the outer transaction's responsibility. */
    void RequireReady(const ViewportSnapshot& baseline, int width, int height, int fullscreen) const;
    /** @brief Calls exactly once with x/y=-1 after readiness; only thread ownership is checked on return, leaving flush and actual presentation verification to the enclosing transaction. */
    void Invoke(const ViewportSnapshot& baseline, int width, int height, int fullscreen) const;
    /** @brief After the caller's required rendering flush, requires retained owner/window/type and exact resulting engine dimensions/mode; device readback remains separately required. */
    void VerifyTarget(const ViewportSnapshot& baseline, int width, int height, int fullscreen) const;
private:
    /** @brief Rejects nonpositive dimensions and noncanonical engine mode arguments. */
    static void RequireTarget(int width, int height, int fullscreen);
};
}
