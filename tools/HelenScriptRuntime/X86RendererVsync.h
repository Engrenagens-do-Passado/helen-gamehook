#pragma once
#include "X86RendererBinding.h"

namespace helen::script {
/** @brief Connects the existing native VSync service to private renderer snapshots with engine-thread/type/device revalidation around every operation. */
class X86RendererVsync final {
private:
    /** @brief Required renderer binding outlives this adapter and its snapshots; caller still excludes concurrent destruction. */
    const X86RendererBinding& Renderer;
public:
    /** @brief Borrows immutable native identity authority without reading or mutating engine state. */
    explicit X86RendererVsync(const X86RendererBinding& renderer) noexcept;
    /** @brief Requires retained native identities and existing registered idle-device policy authority without mutation. */
    void RequireReady(const RendererSnapshot& snapshot) const;
    /** @brief Reads actual presentation, not desired policy, with identity checks before and after the COM query. */
    bool ReadEnabled(const RendererSnapshot& snapshot) const;
    /** @brief Publishes only for the retained validated device and revalidates afterward; any failure after mutation belongs to the enclosing transaction's sticky lock. */
    void Publish(const RendererSnapshot& snapshot, bool enabled) const;
    /** @brief Requires actual post-reset VSync to match, retaining engine/device identity throughout; does not reset or publish UI state. */
    void Verify(const RendererSnapshot& snapshot, bool enabled) const;
};
}
