#include "X86RendererBinding.h"
#include "LiveProfileReader.h"
#include "X86ViewportBinding.h"
#include <HelenHook/JsonParser.h>
#include <wrl/client.h>
#include <cstring>
#include <stdexcept>
#include <utility>
#include <algorithm>
#include <limits>

namespace helen::script {
X86RendererBinding X86RendererBinding::Parse(std::string_view json, MainImageThreadBinding engineThread) {
    if (json.empty() || json.size() > 16384) { throw std::invalid_argument("Renderer descriptor exceeds bound"); }
    const auto root = JsonParser::Parse(json);
    if (!root) { throw std::invalid_argument("Renderer descriptor requires valid JSON"); }
    LiveProfileReader::Object(*root,5);
    return X86RendererBinding(*root,std::move(engineThread));
}
X86RendererBinding::X86RendererBinding(const JsonValue& root, MainImageThreadBinding engineThread)
    : EngineThread(std::move(engineThread)), Owner(X86MainImagePointerBinding::Parse(LiveProfileReader::Member(root,"owner"))),
      Type(X86VtableBinding::Parse(LiveProfileReader::Member(root,"vtable"))),
      ByteSize(static_cast<std::size_t>(LiveProfileReader::Integer(root,"byteSize",12,65536))),
      DeviceOffset(static_cast<std::size_t>(LiveProfileReader::Integer(root,"deviceOffset",4,65532))),
      BusyOffset(static_cast<std::size_t>(LiveProfileReader::Integer(root,"busyOffset",4,65532))) {
    if (DeviceOffset % 4 != 0 || BusyOffset % 4 != 0 || DeviceOffset == BusyOffset ||
        DeviceOffset > ByteSize-4 || BusyOffset > ByteSize-4) {
        throw std::invalid_argument("Renderer device and busy fields require distinct aligned complete DWORDs beyond the type header");
    }
}
IDirect3DDevice9* X86RendererBinding::ReadDevice(void* object) const {
    EngineThread.Require();
    Owner.RequireSame(object);
    const auto bytes = Type.Capture(object,ByteSize);
    std::uint32_t busy = 0;
    std::uint32_t device = 0;
    std::memcpy(&busy,bytes.data()+BusyOffset,sizeof(busy));
    std::memcpy(&device,bytes.data()+DeviceOffset,sizeof(device));
    if (busy != 0 || device == 0) { throw std::runtime_error("Renderer is busy or its device is absent"); }
    Owner.RequireSame(object);
    EngineThread.Require();
    return reinterpret_cast<IDirect3DDevice9*>(static_cast<std::uintptr_t>(device));
}
void X86RendererBinding::RequireDevice(void* object, IDirect3DDevice9* device) const {
    if (ReadDevice(object) != device) { throw std::runtime_error("Renderer device identity changed"); }
}
void X86RendererBinding::RequireSuccess(HRESULT result, const char* operation) {
    if (FAILED(result)) { throw std::runtime_error(std::string(operation)+" HRESULT="+std::to_string(result)); }
}
RendererSnapshot X86RendererBinding::Capture() const {
    EngineThread.Require();
    void* const object = Owner.Capture();
    IDirect3DDevice9* const device = ReadDevice(object);
    const HRESULT cooperative = device->TestCooperativeLevel();
    if (cooperative != D3D_OK) { throw std::runtime_error("Renderer device is not operational; HRESULT="+std::to_string(cooperative)); }
    RequireDevice(object,device);
    Microsoft::WRL::ComPtr<IDirect3DSwapChain9> chain;
    RequireSuccess(device->GetSwapChain(0,chain.GetAddressOf()),"GetSwapChain");
    if (!chain) { throw std::runtime_error("Renderer returned no primary swap chain"); }
    RequireDevice(object,device);
    D3DPRESENT_PARAMETERS presentation{};
    RequireSuccess(chain->GetPresentParameters(&presentation),"GetPresentParameters");
    chain.Reset();
    RequireDevice(object,device);
    return RendererSnapshot(*this,object,device,presentation);
}
void X86RendererBinding::RequireIdentity(const RendererSnapshot& snapshot) const {
    if (&snapshot.Binding != this) { throw std::invalid_argument("Renderer snapshot belongs to another binding"); }
    RequireDevice(snapshot.Object,snapshot.Device);
}
RendererSnapshot X86RendererBinding::CaptureForViewport(const X86ViewportBinding& viewport, const ViewportSnapshot& expected) const {
    viewport.RequireSameDisplay(expected);
    auto renderer = Capture();
    // Windowed presentation can use a subrectangle of retained backbuffer capacity.
    // Exclusive fullscreen instead requires the exact requested display dimensions.
    const bool dimensionsAgree = expected.Fullscreen
        ? renderer.Presentation.BackBufferWidth == expected.Width && renderer.Presentation.BackBufferHeight == expected.Height
        : renderer.Presentation.BackBufferWidth >= expected.Width && renderer.Presentation.BackBufferHeight >= expected.Height;
    if (renderer.Presentation.hDeviceWindow != expected.Object.Window.Window ||
        !dimensionsAgree ||
        (renderer.Presentation.Windowed == FALSE) != expected.Fullscreen) {
        throw std::runtime_error("Viewport and actual Direct3D presentation disagree: viewport="+
            std::to_string(expected.Width)+"x"+std::to_string(expected.Height)+
            " fullscreen="+std::to_string(expected.Fullscreen)+
            " hwnd="+std::to_string(reinterpret_cast<std::uintptr_t>(expected.Object.Window.Window))+
            "; presentation="+std::to_string(renderer.Presentation.BackBufferWidth)+"x"+
            std::to_string(renderer.Presentation.BackBufferHeight)+
            " windowed="+std::to_string(renderer.Presentation.Windowed)+
            " hwnd="+std::to_string(reinterpret_cast<std::uintptr_t>(renderer.Presentation.hDeviceWindow)));
    }
    viewport.RequireSameDisplay(expected);
    RequireIdentity(renderer);
    return renderer;
}
std::vector<D3d9DisplayMode> X86RendererBinding::EnumerateFullscreenModes(const RendererSnapshot& snapshot) const {
    RequireIdentity(snapshot);
    D3DDEVICE_CREATION_PARAMETERS creation{};
    RequireSuccess(snapshot.Device->GetCreationParameters(&creation),"GetCreationParameters");
    RequireIdentity(snapshot);
    Microsoft::WRL::ComPtr<IDirect3D9> direct;
    RequireSuccess(snapshot.Device->GetDirect3D(direct.GetAddressOf()),"GetDirect3D");
    if (!direct) { throw std::runtime_error("Device has no Direct3D interface"); }
    RequireIdentity(snapshot);
    D3DDISPLAYMODE desktop{};
    RequireSuccess(direct->GetAdapterDisplayMode(creation.AdapterOrdinal,&desktop),"GetAdapterDisplayMode");
    RequireIdentity(snapshot);
    Microsoft::WRL::ComPtr<IDirect3DSurface9> surface;
    RequireSuccess(snapshot.Device->GetBackBuffer(0,0,D3DBACKBUFFER_TYPE_MONO,surface.GetAddressOf()),"GetBackBuffer");
    if (!surface) { throw std::runtime_error("Device has no primary backbuffer"); }
    RequireIdentity(snapshot);
    D3DSURFACE_DESC description{};
    RequireSuccess(surface->GetDesc(&description),"GetDesc");
    surface.Reset();
    RequireIdentity(snapshot);
    const HRESULT compatibility = direct->CheckDeviceType(creation.AdapterOrdinal,creation.DeviceType,desktop.Format,description.Format,FALSE);
    RequireIdentity(snapshot);
    if (compatibility == D3DERR_NOTAVAILABLE) { return {}; }
    RequireSuccess(compatibility,"CheckDeviceType");
    const UINT count = direct->GetAdapterModeCount(creation.AdapterOrdinal,desktop.Format);
    RequireIdentity(snapshot);
    if (count > 65536) { throw std::runtime_error("Driver mode catalog exceeds native bound"); }
    std::vector<D3d9DisplayMode> modes;
    for (UINT index = 0; index < count; ++index) {
        D3DDISPLAYMODE mode{};
        RequireSuccess(direct->EnumAdapterModes(creation.AdapterOrdinal,desktop.Format,index,&mode),"EnumAdapterModes");
        RequireIdentity(snapshot);
        if (mode.Width == 0 || mode.Height == 0 || mode.Width > static_cast<UINT>(std::numeric_limits<int>::max()) ||
            mode.Height > static_cast<UINT>(std::numeric_limits<int>::max())) {
            throw std::runtime_error("Driver returned invalid display dimensions");
        }
        const D3d9DisplayMode candidate(static_cast<int>(mode.Width),static_cast<int>(mode.Height));
        if (std::find(modes.begin(),modes.end(),candidate) == modes.end()) { modes.push_back(candidate); }
    }
    return modes;
}
void X86RendererBinding::RequireDisplayTarget(const RendererSnapshot& snapshot, int width, int height, int fullscreen) const {
    if (width <= 0 || height <= 0 || (fullscreen != 0 && fullscreen != 1)) {
        throw std::invalid_argument("Display target requires positive dimensions and an exact fullscreen flag");
    }
    RequireIdentity(snapshot);
    if (fullscreen == 1) {
        const auto modes = EnumerateFullscreenModes(snapshot);
        if (std::find(modes.begin(),modes.end(),D3d9DisplayMode(width,height)) == modes.end()) {
            throw std::invalid_argument("Fullscreen target is not supported by the active adapter");
        }
    }
}
void X86RendererBinding::RequireMultisampleTarget(const RendererSnapshot& snapshot, int samples, int fullscreen,
    std::span<const D3DFORMAT> formats) const {
    if (samples < 1 || samples > 16 || (fullscreen != 0 && fullscreen != 1) || formats.empty() || formats.size() > 16) {
        throw std::invalid_argument("Multisample target requires exact sample count, mode and bounded required formats");
    }
    RequireIdentity(snapshot);
    D3DDEVICE_CREATION_PARAMETERS creation{};
    RequireSuccess(snapshot.Device->GetCreationParameters(&creation),"GetCreationParameters");
    RequireIdentity(snapshot);
    Microsoft::WRL::ComPtr<IDirect3D9> direct;
    RequireSuccess(snapshot.Device->GetDirect3D(direct.GetAddressOf()),"GetDirect3D");
    if (!direct) { throw std::runtime_error("Device has no Direct3D interface"); }
    RequireIdentity(snapshot);
    const D3DMULTISAMPLE_TYPE type = samples == 1 ? D3DMULTISAMPLE_NONE : static_cast<D3DMULTISAMPLE_TYPE>(samples);
    for (D3DFORMAT format : formats) {
        DWORD quality = 0;
        const HRESULT result = direct->CheckDeviceMultiSampleType(creation.AdapterOrdinal,creation.DeviceType,format,
            fullscreen == 0,type,&quality);
        RequireIdentity(snapshot);
        RequireSuccess(result,"CheckDeviceMultiSampleType");
        if (quality == 0) { throw std::runtime_error("Required render format has no multisample quality levels"); }
    }
}
}
