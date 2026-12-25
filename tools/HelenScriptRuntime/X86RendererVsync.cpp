#include "X86RendererVsync.h"
#include <HelenHook/D3d9VsyncBinding.h>

namespace helen::script {
X86RendererVsync::X86RendererVsync(const X86RendererBinding& renderer) noexcept : Renderer(renderer) {}
void X86RendererVsync::RequireReady(const RendererSnapshot& snapshot) const {
    Renderer.RequireIdentity(snapshot);
    D3d9VsyncBinding(*snapshot.Device).RequireReady();
    Renderer.RequireIdentity(snapshot);
}
bool X86RendererVsync::ReadEnabled(const RendererSnapshot& snapshot) const {
    Renderer.RequireIdentity(snapshot);
    const bool enabled = D3d9VsyncBinding(*snapshot.Device).ReadEnabled();
    Renderer.RequireIdentity(snapshot);
    return enabled;
}
void X86RendererVsync::Publish(const RendererSnapshot& snapshot, bool enabled) const {
    Renderer.RequireIdentity(snapshot);
    D3d9VsyncBinding(*snapshot.Device).Publish(enabled);
    Renderer.RequireIdentity(snapshot);
}
void X86RendererVsync::Verify(const RendererSnapshot& snapshot, bool enabled) const {
    Renderer.RequireIdentity(snapshot);
    D3d9VsyncBinding(*snapshot.Device).Verify(enabled);
    Renderer.RequireIdentity(snapshot);
}
}
