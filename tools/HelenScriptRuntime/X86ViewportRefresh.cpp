#include "X86ViewportRefresh.h"
#include "X86RefreshStartupHook.h"
#include "X86RefreshInvocation.h"
#include <stdexcept>
#include <utility>

namespace helen::script {
X86ViewportRefresh::X86ViewportRefresh(const X86ViewportBinding& viewport, const X86RendererBinding& renderer,
    X86RefreshDefinition definition, MainImageCodeBinding entry, MainImageThreadBinding engineThread)
    : Viewport(viewport), Renderer(renderer), Definition(std::move(definition)), Entry(std::move(entry)), EngineThread(std::move(engineThread)) {
    if (Definition.DeviceOffset != Renderer.DeviceOffset) { throw std::invalid_argument("Refresh and renderer device layouts differ"); }
#if !defined(_M_IX86)
    throw std::runtime_error("Viewport refresh requires x86");
#endif
}
void X86ViewportRefresh::VerifyDisplay(const ViewportSnapshot& viewport, const RendererSnapshot& renderer) const {
    EngineThread.Require();
    Renderer.RequireIdentity(renderer);
    (void)Renderer.CaptureForViewport(Viewport,viewport);
    Renderer.RequireIdentity(renderer);
    EngineThread.Require();
}
void X86ViewportRefresh::RequireReady(const ViewportSnapshot& viewport, const RendererSnapshot& renderer) const {
#if defined(_M_IX86)
    VerifyDisplay(viewport,renderer);
    X86RefreshStartupHook::RequireInstalled(Definition);
    (void)Entry.Resolve();
    EngineThread.Require();
#else
    (void)viewport;
    (void)renderer;
    throw std::runtime_error("Viewport refresh requires x86");
#endif
}
void X86ViewportRefresh::Invoke(const ViewportSnapshot& viewport, const RendererSnapshot& renderer) const {
    RequireReady(viewport,renderer);
#if defined(_M_IX86)
    X86RefreshInvocation::Invoke(Definition,Entry,viewport.Object.Object,
        reinterpret_cast<std::uintptr_t>(renderer.Object),reinterpret_cast<std::uintptr_t>(renderer.Device),
        viewport.Width,viewport.Height,viewport.Fullscreen ? 1 : 0);
    EngineThread.Require();
#endif
}
}
