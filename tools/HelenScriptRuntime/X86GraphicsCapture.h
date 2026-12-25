#pragma once
#include "GraphicsNativeSnapshot.h"
#include "MainImagePayloadBinding.h"
#include "X86ViewportBinding.h"
#include "X86RendererVsync.h"
#include "X86OwnerInt32Binding.h"
#include "X86ConfigCacheReader.h"
#include "IniNumericBinding.h"
#include "NumericStateProjection.h"

namespace helen::script {
class X86SessionConfig;
/** @brief Native-only graphics capture composition; caller owns executable admission, filename authorization, required rendering flush and exclusion of concurrent lifetime changes. */
class X86GraphicsCapture final {
private:
    /** @brief Required complete main-image settings payload source. */
    const MainImagePayloadBinding& Payload;
    /** @brief Required typed viewport/window source. */
    const X86ViewportBinding& Viewport;
    /** @brief Required operational renderer/device source. */
    const X86RendererBinding& Renderer;
    /** @brief Required actual presentation reader for the same renderer binding. */
    const X86RendererVsync& Vsync;
    /** @brief Required separate owner-bound integer source. */
    const X86OwnerInt32Binding& Scalar;
    /** @brief Required owner-thread cache reader for the authorized logical filename. */
    const X86ConfigCacheReader& Cache;
    /** @brief Required independently approved auxiliary field and value domain. */
    const IniNumericBinding& AuxiliaryField;
    /** @brief Required pack-owned mapping from this payload and the six fixed graphics observation roles. */
    const NumericStateProjection& Projection;
public:
    /** @brief Borrows immutable approved bindings without observing engine state; every dependency must outlive captures and their snapshots. */
    X86GraphicsCapture(const MainImagePayloadBinding& payload,const X86ViewportBinding& viewport,const X86RendererBinding& renderer,
        const X86RendererVsync& vsync,const X86OwnerInt32Binding& scalar,const X86ConfigCacheReader& cache,
        const IniNumericBinding& auxiliaryField,const NumericStateProjection& projection);
    /** @brief Captures and rechecks complete native inputs without mutation or retries; observations are fullscreen, VSync, scalar, width, height and auxiliary cache value. */
    GraphicsNativeSnapshot Capture(const std::wstring& filename) const;
    /** @brief Reads only the selected pack-declared source; cache filename validation occurs only for the auxiliary observation. */
    double ReadField(std::uint32_t field,const X86SessionConfig& session) const;
    /** @brief Returns driver-supported fullscreen dimensions without consulting unrelated viewport, config or scalar sources. */
    std::vector<double> CaptureFullscreenModes() const;
    /** @brief Captures game-window work-area width/height, viewport width/height/fullscreen and monitor width/height, without renderer/config dependencies. */
    std::vector<double> CaptureWindowFacts() const;
    /** @brief Revalidates original viewport/window/renderer/cache/scalar ownership after legitimate display/value changes; scalar must match the explicit expected target. */
    void RequireRetained(const GraphicsNativeSnapshot& snapshot,double scalar) const;
};
}
