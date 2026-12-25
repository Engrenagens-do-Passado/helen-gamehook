#pragma once
#include "X86ViewportBinding.h"
#include "X86RendererBinding.h"
#include "X86RendererVsync.h"
#include <string>

namespace helen::script {
/** @brief Exercises composed native capture with owned PE storage and the enclosing fixture's real hidden-window device. */
class GraphicsCaptureFixture final {
public:
    /** @brief Validates source precedence, retained observations and mutation refusal without writing game or user files. */
    static void Run(const X86ViewportBinding& viewport,const X86RendererBinding& renderer,const X86RendererVsync& vsync,
        const std::string& payloadLayout,const std::string& projection,const std::string& codec,const std::string& fields);
};
}
