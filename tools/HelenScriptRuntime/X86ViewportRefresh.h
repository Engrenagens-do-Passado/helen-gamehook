#pragma once
#include "X86ViewportBinding.h"
#include "X86RendererBinding.h"
#include "X86RefreshDefinition.h"

namespace helen::script {
/** @brief Native same-size operation composed with typed viewport/device observations; the outer transaction owns lifetime exclusion, flushes and final settings readback. */
class X86ViewportRefresh final {
private:
    /** @brief Required viewport binding outlives the operation and its snapshots. */
    const X86ViewportBinding& Viewport;
    /** @brief Required renderer binding retains type and device-field authority. */
    const X86RendererBinding& Renderer;
    /** @brief Immutable admitted refresh metadata is owned independently of the caller's document lifetime. */
    const X86RefreshDefinition Definition;
    /** @brief Exact native resize entry, not an address supplied by a worker. */
    const MainImageCodeBinding Entry;
    /** @brief Explicit initialized engine-thread authority surrounds native execution. */
    const MainImageThreadBinding EngineThread;
public:
    /** @brief Retains declarations without process reads; rejects conflicting renderer/device layouts and unsupported native architecture. */
    X86ViewportRefresh(const X86ViewportBinding& viewport, const X86RendererBinding& renderer,
        X86RefreshDefinition definition, MainImageCodeBinding entry, MainImageThreadBinding engineThread);
    /** @brief Requires same live display/identities, installed hook and exact resize code before mutation. */
    void RequireReady(const ViewportSnapshot& viewport, const RendererSnapshot& renderer) const;
    /** @brief Invokes once using private validated identities and unchanged dimensions/mode; consumption is required but is not reset/readback success. */
    void Invoke(const ViewportSnapshot& viewport, const RendererSnapshot& renderer) const;
    /** @brief After the outer rendering flush, requires retained ownership and same actual window/dimensions/mode; does not verify VSync, MSAA or effects. */
    void VerifyDisplay(const ViewportSnapshot& viewport, const RendererSnapshot& renderer) const;
};
}
