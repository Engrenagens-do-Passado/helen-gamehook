#pragma once
#include "D3d9DisplayRequest.h"
#include "X86ViewportResize.h"
#include "X86ViewportRefresh.h"
#include "X86RendererVsync.h"
#include "X86RenderingFlush.h"
#include "MainImagePayloadBinding.h"

namespace helen::script {
/** @brief Native display phase validates capabilities, performs at most one resize/refresh, flushes and verifies actual presentation; caller owns the sticky mutation boundary. */
class X86DisplayApplication final {
private:
    /** @brief Required typed viewport/window ownership authority. */
    const X86ViewportBinding& Viewport;
    /** @brief Required renderer/device ownership and driver capability reader. */
    const X86RendererBinding& Renderer;
    /** @brief Required registered-device policy publisher and actual VSync reader. */
    const X86RendererVsync& Vsync;
    /** @brief Required fixed resize ABI for real dimension/mode changes. */
    const X86ViewportResize& Resize;
    /** @brief Required startup-installed same-size refresh path; never an unvalidated resize fallback. */
    const X86ViewportRefresh& Refresh;
    /** @brief Required synchronous rendering barrier after the explicit display call. */
    const X86RenderingFlush& Rendering;
    /** @brief Required main-image source of engine formats used for sample support checks. */
    const MainImagePayloadBinding& Formats;
    /** @brief Unique readonly format field identities, approved natively and bounded to sixteen entries. */
    const std::vector<std::uint32_t> FormatFields;
public:
    /** @brief Validates immutable format roles and borrows initialized services without accessing engine state. */
    X86DisplayApplication(const X86ViewportBinding& viewport,const X86RendererBinding& renderer,const X86RendererVsync& vsync,
        const X86ViewportResize& resize,const X86ViewportRefresh& refresh,const X86RenderingFlush& rendering,
        const MainImagePayloadBinding& formats,std::vector<std::uint32_t> formatFields);
    /** @brief Requires unchanged display/ownership, valid target capabilities and the appropriate installed call path before publishing policy or resetting. */
    void RequireReady(const ViewportSnapshot& viewport,const RendererSnapshot& renderer,const D3d9DisplayRequest& request) const;
    /** @brief Revalidates, publishes a selected VSync override, invokes exactly one required display path, flushes and verifies; a no-op performs no call or flush. */
    void Apply(const ViewportSnapshot& viewport,const RendererSnapshot& renderer,const D3d9DisplayRequest& request) const;
    /** @brief Requires original viewport/window/renderer/device identities and exact actual target dimensions/mode/VSync after the caller's settings/display phases. */
    void Verify(const ViewportSnapshot& viewport,const RendererSnapshot& renderer,const D3d9DisplayRequest& request) const;
private:
    /** @brief Distinguishes true size/mode changes from same-size policy/sample refreshes without engine access. */
    static bool NeedsResize(const ViewportSnapshot& viewport,const D3d9DisplayRequest& request);
};
}
