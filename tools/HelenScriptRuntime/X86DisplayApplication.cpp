#include "X86DisplayApplication.h"
#include <algorithm>
#include <utility>

namespace helen::script {
X86DisplayApplication::X86DisplayApplication(const X86ViewportBinding& viewport,const X86RendererBinding& renderer,
    const X86RendererVsync& vsync,const X86ViewportResize& resize,const X86ViewportRefresh& refresh,const X86RenderingFlush& rendering,
    const MainImagePayloadBinding& formats,std::vector<std::uint32_t> formatFields)
    : Viewport(viewport),Renderer(renderer),Vsync(vsync),Resize(resize),Refresh(refresh),Rendering(rendering),Formats(formats),FormatFields(std::move(formatFields)) {
    if (FormatFields.empty() || FormatFields.size()>16) { throw std::invalid_argument("Display application requires bounded engine format roles"); }
    for (std::size_t index=0; index<FormatFields.size(); ++index) {
        if (Formats.Layout.RequireField(FormatFields[index]).Writable ||
            std::find(FormatFields.begin(),FormatFields.begin()+index,FormatFields[index])!=FormatFields.begin()+index) {
            throw std::invalid_argument("Engine format roles must be unique readonly fields");
        }
    }
}
bool X86DisplayApplication::NeedsResize(const ViewportSnapshot& viewport,const D3d9DisplayRequest& request) {
    return viewport.Width!=static_cast<unsigned>(request.Width) || viewport.Height!=static_cast<unsigned>(request.Height) ||
        viewport.Fullscreen!=(request.Fullscreen==1);
}
void X86DisplayApplication::RequireReady(const ViewportSnapshot& viewport,const RendererSnapshot& renderer,const D3d9DisplayRequest& request) const {
    Viewport.RequireSameDisplay(viewport);
    Renderer.RequireIdentity(renderer);
    (void)Renderer.CaptureForViewport(Viewport,viewport);
    Renderer.RequireDisplayTarget(renderer,request.Width,request.Height,request.Fullscreen);
    if (NeedsResize(viewport,request)) { Resize.RequireReady(viewport,request.Width,request.Height,request.Fullscreen); }
    else if (request.UpdateVsync || request.UpdateSamples) { Refresh.RequireReady(viewport,renderer); }
    const bool actualVsync=Vsync.ReadEnabled(renderer);
    if (!request.UpdateVsync && actualVsync!=request.Vsync) {
        throw std::runtime_error("Unselected actual VSync changed before display application");
    }
    if (request.UpdateVsync) { Vsync.RequireReady(renderer); }
    if (request.UpdateSamples) {
        const auto bytes=Formats.Capture();
        std::vector<D3DFORMAT> formats;
        for (std::uint32_t field : FormatFields) { formats.push_back(static_cast<D3DFORMAT>(Formats.Layout.Read(bytes,field))); }
        Renderer.RequireMultisampleTarget(renderer,request.Samples,request.Fullscreen,formats);
    }
    Viewport.RequireSameDisplay(viewport);
    Renderer.RequireIdentity(renderer);
}
void X86DisplayApplication::Apply(const ViewportSnapshot& viewport,const RendererSnapshot& renderer,const D3d9DisplayRequest& request) const {
    RequireReady(viewport,renderer,request);
    const bool resize=NeedsResize(viewport,request);
    const bool refresh=!resize && (request.UpdateVsync || request.UpdateSamples);
    if (request.UpdateVsync) { Vsync.Publish(renderer,request.Vsync); }
    if (resize) { Resize.Invoke(viewport,request.Width,request.Height,request.Fullscreen); }
    else if (refresh) { Refresh.Invoke(viewport,renderer); }
    if (resize || refresh) { Rendering.Flush(); }
    Verify(viewport,renderer,request);
}
void X86DisplayApplication::Verify(const ViewportSnapshot& viewport,const RendererSnapshot& renderer,const D3d9DisplayRequest& request) const {
    Renderer.RequireIdentity(renderer);
    Resize.VerifyTarget(viewport,request.Width,request.Height,request.Fullscreen);
    const auto current=Viewport.Capture();
    (void)Renderer.CaptureForViewport(Viewport,current);
    Vsync.Verify(renderer,request.Vsync);
    Renderer.RequireIdentity(renderer);
}
}
