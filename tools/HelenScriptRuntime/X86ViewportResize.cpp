#include "X86ViewportResize.h"
#include <stdexcept>
#include <utility>

namespace helen::script {
X86ViewportResize::X86ViewportResize(const X86ViewportBinding& viewport, MainImageCodeBinding entry, MainImageThreadBinding engineThread)
    : Viewport(viewport), Entry(std::move(entry)), EngineThread(std::move(engineThread)) {
#if !defined(_M_IX86)
    throw std::runtime_error("Viewport resize ABI requires an x86 host");
#endif
}
void X86ViewportResize::RequireTarget(int width, int height, int fullscreen) {
    if (width <= 0 || height <= 0 || (fullscreen != 0 && fullscreen != 1)) {
        throw std::invalid_argument("Viewport resize requires positive dimensions and an exact mode");
    }
}
void X86ViewportResize::RequireReady(const ViewportSnapshot& baseline, int width, int height, int fullscreen) const {
    RequireTarget(width,height,fullscreen);
    if (baseline.Width == static_cast<unsigned>(width) && baseline.Height == static_cast<unsigned>(height) && baseline.Fullscreen == (fullscreen == 1)) {
        throw std::invalid_argument("Unchanged viewport requires the separately approved same-size refresh operation");
    }
    EngineThread.Require();
    Viewport.RequireSameDisplay(baseline);
    (void)Entry.Resolve();
    EngineThread.Require();
}
void X86ViewportResize::Invoke(const ViewportSnapshot& baseline, int width, int height, int fullscreen) const {
    RequireReady(baseline,width,height,fullscreen);
#if defined(_M_IX86)
    /** @brief Fixed engine ABI; ECX is the validated viewport and five stack arguments are callee-cleaned. */
    using Resize = void(__thiscall*)(void*,unsigned,unsigned,int,int,int);
    const auto resize = reinterpret_cast<Resize>(Entry.Resolve());
    resize(baseline.Object.Object,static_cast<unsigned>(width),static_cast<unsigned>(height),fullscreen,-1,-1);
    EngineThread.Require();
#else
    throw std::runtime_error("Viewport resize ABI requires an x86 host");
#endif
}
void X86ViewportResize::VerifyTarget(const ViewportSnapshot& baseline, int width, int height, int fullscreen) const {
    RequireTarget(width,height,fullscreen);
    EngineThread.Require();
    Viewport.RequireIdentity(baseline);
    const auto current = Viewport.Capture();
    if (current.Width != static_cast<unsigned>(width) || current.Height != static_cast<unsigned>(height) || current.Fullscreen != (fullscreen == 1)) {
        throw std::runtime_error("Viewport did not reach the required display target");
    }
    Viewport.RequireIdentity(baseline);
}
}
