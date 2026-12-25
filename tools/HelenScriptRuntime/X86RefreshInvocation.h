#pragma once
#include "X86RefreshDefinition.h"
#include "RefreshRuntimeApi.h"

namespace helen::script {
/** @brief Fixed native anchored resize operation; the enclosing owner-thread transaction must first validate borrowed viewport/renderer/device identities and unchanged display state. */
class HELEN_REFRESH_API X86RefreshInvocation final {
public:
    /** @brief Requires installed matching hook, positive dimensions and native identities, invokes the approved resize once with x/y=-1, then requires decision consumption; does not claim successful Reset or publish settings. */
    static void Invoke(const X86RefreshDefinition& definition, const MainImageCodeBinding& resize,
        void* viewport, std::uintptr_t renderer, std::uintptr_t device, unsigned width, unsigned height, int fullscreen);
};
}
