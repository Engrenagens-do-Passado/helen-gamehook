#include "X86GraphicsCapture.h"
#include "X86SessionConfig.h"
#include <array>
#include <stdexcept>
#include <utility>
#include <system_error>

namespace helen::script {
std::vector<double> X86GraphicsCapture::CaptureWindowFacts() const {
    const ViewportSnapshot viewport=Viewport.Capture();
    const HWND window=viewport.Object.Window.Window;
    const HMONITOR monitor=MonitorFromWindow(window,MONITOR_DEFAULTTONULL);
    if (!monitor) { throw std::runtime_error("Game window has no current monitor"); }
    MONITORINFO before{};
    before.cbSize=sizeof(before);
    if (!GetMonitorInfoW(monitor,&before)) { throw std::system_error(GetLastError(),std::system_category(),"Read game-window monitor"); }
    Viewport.RequireSameDisplay(viewport);
    const double width=static_cast<double>(before.rcWork.right)-before.rcWork.left;
    const double height=static_cast<double>(before.rcWork.bottom)-before.rcWork.top;
    const double desktopWidth=static_cast<double>(before.rcMonitor.right)-before.rcMonitor.left;
    const double desktopHeight=static_cast<double>(before.rcMonitor.bottom)-before.rcMonitor.top;
    if (width<=0 || height<=0 || desktopWidth<=0 || desktopHeight<=0) { throw std::runtime_error("Game-window monitor has invalid dimensions"); }
    MONITORINFO after{};
    after.cbSize=sizeof(after);
    if (!GetMonitorInfoW(monitor,&after)) { throw std::system_error(GetLastError(),std::system_category(),"Recheck game-window monitor"); }
    Viewport.RequireSameDisplay(viewport);
    if (MonitorFromWindow(window,MONITOR_DEFAULTTONULL)!=monitor || !EqualRect(&before.rcWork,&after.rcWork) ||
        !EqualRect(&before.rcMonitor,&after.rcMonitor)) {
        throw std::runtime_error("Game-window monitor changed during capture");
    }
    return {width,height,static_cast<double>(viewport.Width),static_cast<double>(viewport.Height),viewport.Fullscreen ? 1.0 : 0.0,desktopWidth,desktopHeight};
}
std::vector<double> X86GraphicsCapture::CaptureFullscreenModes() const {
    const RendererSnapshot renderer=Renderer.Capture();
    const std::vector<D3d9DisplayMode> modes=Renderer.EnumerateFullscreenModes(renderer);
    std::vector<double> values;
    values.reserve(modes.size()*2);
    for (const D3d9DisplayMode& mode : modes) {
        values.push_back(mode.Width);
        values.push_back(mode.Height);
    }
    Renderer.RequireIdentity(renderer);
    return values;
}
X86GraphicsCapture::X86GraphicsCapture(const MainImagePayloadBinding& payload,const X86ViewportBinding& viewport,
    const X86RendererBinding& renderer,const X86RendererVsync& vsync,const X86OwnerInt32Binding& scalar,
    const X86ConfigCacheReader& cache,const IniNumericBinding& auxiliaryField,const NumericStateProjection& projection)
    : Payload(payload),Viewport(viewport),Renderer(renderer),Vsync(vsync),Scalar(scalar),Cache(cache),
      AuxiliaryField(auxiliaryField),Projection(projection) {}
GraphicsNativeSnapshot X86GraphicsCapture::Capture(const std::wstring& filename) const {
    auto payload = Payload.Capture();
    auto viewport = Viewport.Capture();
    const auto renderer = Renderer.CaptureForViewport(Viewport,viewport);
    const auto scalar = Scalar.Capture();
    const auto cache = Cache.CaptureIdentity();
    const auto auxiliary = Cache.ReadField(AuxiliaryField,filename);
    (void)AuxiliaryField.Encode(auxiliary);
    const bool vsync = Vsync.ReadEnabled(renderer);
    const std::array<double,6> observations{viewport.Fullscreen ? 1.0 : 0.0,vsync ? 1.0 : 0.0,
        static_cast<double>(scalar.Value),static_cast<double>(viewport.Width),static_cast<double>(viewport.Height),static_cast<double>(auxiliary)};
    auto values = Projection.Project(payload,observations);
    if (Cache.ReadField(AuxiliaryField,filename)!=auxiliary) { throw std::runtime_error("Auxiliary cache state changed during graphics capture"); }
    Scalar.Verify(scalar,scalar.Value);
    Viewport.RequireSameDisplay(viewport);
    (void)Renderer.CaptureForViewport(Viewport,viewport);
    Renderer.RequireIdentity(renderer);
    Vsync.Verify(renderer,vsync);
    if (Payload.Capture()!=payload) { throw std::runtime_error("Settings payload changed during graphics capture"); }
    Cache.RequireIdentity(cache);
    return GraphicsNativeSnapshot(std::move(payload),std::move(viewport),renderer,scalar,cache,std::move(values));
}
double X86GraphicsCapture::ReadField(std::uint32_t field,const X86SessionConfig& session) const {
    const auto& source=Projection.RequireSource(field);
    if (source.Kind==NumericStateSourceKind::Payload) {
        const double value=Payload.Layout.Read(Payload.Capture(),source.Index);
        if (Payload.Layout.Read(Payload.Capture(),source.Index)!=value) { throw std::runtime_error("Selected graphics payload field changed during read"); }
        return value;
    }
    if (source.Index==0 || source.Index==3 || source.Index==4) {
        const auto viewport=Viewport.Capture();
        Viewport.RequireSameDisplay(viewport);
        if (source.Index==0) { return viewport.Fullscreen ? 1.0 : 0.0; }
        return source.Index==3 ? static_cast<double>(viewport.Width) : static_cast<double>(viewport.Height);
    } else if (source.Index==1) {
        const auto renderer=Renderer.Capture();
        const bool enabled=Vsync.ReadEnabled(renderer);
        Vsync.Verify(renderer,enabled);
        return enabled ? 1.0 : 0.0;
    } else if (source.Index==2) {
        const auto scalar=Scalar.Capture();
        Scalar.Verify(scalar,scalar.Value);
        return static_cast<double>(scalar.Value);
    } else if (source.Index==5) {
        const std::wstring filename=session.ReadNativeFilename();
        const auto cache=Cache.CaptureIdentity();
        const double value=Cache.ReadField(AuxiliaryField,filename);
        (void)AuxiliaryField.Encode(value);
        if (Cache.ReadField(AuxiliaryField,filename)!=value || session.ReadNativeFilename()!=filename) {
            throw std::runtime_error("Auxiliary graphics source changed during read");
        }
        Cache.RequireIdentity(cache);
        return value;
    }
    throw std::invalid_argument("Graphics read names an unsupported native observation");
}
void X86GraphicsCapture::RequireRetained(const GraphicsNativeSnapshot& snapshot,double scalar) const {
    Viewport.RequireIdentity(snapshot.Viewport);
    Renderer.RequireIdentity(snapshot.Renderer);
    Scalar.Verify(snapshot.Scalar,scalar);
    Cache.RequireIdentity(snapshot.Cache);
}
}
