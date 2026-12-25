#include <HelenHook/D3d9VsyncBinding.h>
#include <HelenHook/D3d9TextureReplacementHookSet.h>
#include <wrl/client.h>
#include <stdexcept>
#include <string>

namespace helen {
D3d9VsyncBinding::D3d9VsyncBinding(IDirect3DDevice9& device) noexcept : Device(device) {}
void D3d9VsyncBinding::RequireReady() const {
    if (!D3d9TextureReplacementHookSet::CanSetVsyncOverride(Device)) {
        throw std::runtime_error("VSync requires an active registered idle device");
    }
}
bool D3d9VsyncBinding::ReadEnabled() const {
    const HRESULT cooperative = Device.TestCooperativeLevel();
    if (cooperative != D3D_OK) { throw std::runtime_error("VSync device is not operational; HRESULT="+std::to_string(cooperative)); }
    Microsoft::WRL::ComPtr<IDirect3DSwapChain9> chain;
    const HRESULT acquired = Device.GetSwapChain(0,chain.GetAddressOf());
    if (FAILED(acquired) || !chain) { throw std::runtime_error("VSync primary swap chain unavailable; HRESULT="+std::to_string(acquired)); }
    D3DPRESENT_PARAMETERS parameters{};
    const HRESULT captured = chain->GetPresentParameters(&parameters);
    if (FAILED(captured)) { throw std::runtime_error("VSync presentation unavailable; HRESULT="+std::to_string(captured)); }
    const UINT interval = parameters.PresentationInterval;
    if (interval == D3DPRESENT_INTERVAL_IMMEDIATE) { return false; }
    if (interval == D3DPRESENT_INTERVAL_DEFAULT || interval == D3DPRESENT_INTERVAL_ONE) { return true; }
    throw std::runtime_error("Actual presentation interval is outside the Boolean VSync contract");
}
void D3d9VsyncBinding::Publish(bool enabled) const {
    const auto mode = enabled ? D3d9VsyncOverride::ForceOn : D3d9VsyncOverride::ForceOff;
    if (!D3d9TextureReplacementHookSet::TrySetVsyncOverride(Device,mode)) {
        throw std::runtime_error("VSync publication refused by the registered-device owner");
    }
}
void D3d9VsyncBinding::Verify(bool enabled) const {
    if (ReadEnabled() != enabled) { throw std::runtime_error("Actual VSync does not match the requested state"); }
}
}
