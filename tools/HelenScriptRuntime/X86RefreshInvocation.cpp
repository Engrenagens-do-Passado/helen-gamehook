#include "X86RefreshInvocation.h"
#include "X86RefreshStartupHook.h"
#include "X86RefreshActivation.h"
#include "X86AnchoredResize.h"
#include <limits>
#include <stdexcept>

namespace helen::script {
void X86RefreshInvocation::Invoke(const X86RefreshDefinition& definition, const MainImageCodeBinding& resize,
    void* viewport, std::uintptr_t renderer, std::uintptr_t device, unsigned width, unsigned height, int fullscreen) {
    if (!viewport || !renderer || !device || width == 0 || height == 0 ||
        width > static_cast<unsigned>(std::numeric_limits<int>::max()) || height > static_cast<unsigned>(std::numeric_limits<int>::max()) ||
        (fullscreen != 0 && fullscreen != 1)) {
        throw std::invalid_argument("Anchored refresh requires native identities and a valid display size/mode");
    }
    X86RefreshStartupHook::RequireInstalled(definition);
    const auto chain = definition.ResolveReturnChain();
    const auto entry = reinterpret_cast<X86AnchoredResize::Resize>(resize.Resolve());
    X86RefreshActivation activation(chain, renderer, device);
    if (!X86AnchoredResize::Invoke(entry, viewport, width, height, fullscreen, &activation,
        X86RefreshActivation::Publish, X86RefreshActivation::Clear)) {
        throw std::runtime_error("Anchored refresh publication refused before resize");
    }
    if (!activation.WasConsumed()) { throw std::runtime_error("Resize returned without consuming the approved refresh decision"); }
}
}
