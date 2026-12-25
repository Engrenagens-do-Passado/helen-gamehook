#pragma once
#include <windows.h>
#include <d3d9.h>
#include <wrl/client.h>
#include <memory>
#include <stdexcept>

/** @brief Verifies the actual loaded runtime owns a hidden D3D device's presentation interception, with no fixture-installed hook set. */
class RuntimeD3dOwnerChecks final {
public:
    /** @brief Creates, resets and releases one hidden windowed device, checking both hook ownership and actual backbuffer dimensions. */
    static void Run() {
        const std::unique_ptr<std::remove_pointer_t<HWND>,decltype(&Destroy)> window(
            CreateWindowExW(0,L"STATIC",L"Helen normal runtime D3D fixture",WS_POPUP,0,0,64,64,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr),Destroy);
        if (!window || IsWindowVisible(window.get())) { throw std::runtime_error("Normal runtime D3D fixture requires a hidden owned window"); }
        Microsoft::WRL::ComPtr<IDirect3D9> direct;
        direct.Attach(Direct3DCreate9(D3D_SDK_VERSION));
        if (!direct) { throw std::runtime_error("Normal runtime D3D creation failed"); }
        D3DPRESENT_PARAMETERS parameters{};
        parameters.Windowed=TRUE; parameters.hDeviceWindow=window.get();
        parameters.BackBufferWidth=64; parameters.BackBufferHeight=64;
        parameters.BackBufferFormat=D3DFMT_A8R8G8B8; parameters.BackBufferCount=1;
        parameters.SwapEffect=D3DSWAPEFFECT_DISCARD; parameters.PresentationInterval=D3DPRESENT_INTERVAL_IMMEDIATE;
        Microsoft::WRL::ComPtr<IDirect3DDevice9> device;
        if (FAILED(direct->CreateDevice(D3DADAPTER_DEFAULT,D3DDEVTYPE_HAL,window.get(),D3DCREATE_SOFTWARE_VERTEXPROCESSING,&parameters,device.GetAddressOf()))) {
            throw std::runtime_error("Normal runtime hidden device creation failed");
        }
        void** table=*reinterpret_cast<void***>(device.Get());
        HMODULE owner=nullptr;
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(table[16]),&owner) || owner!=GetModuleHandleW(L"HelenGameHook.dll")) {
            throw std::runtime_error("Normal runtime does not own the device Reset hook");
        }
        parameters.BackBufferWidth=73;
        if (FAILED(device->Reset(&parameters))) { throw std::runtime_error("Normal runtime intercepted Reset failed"); }
        Microsoft::WRL::ComPtr<IDirect3DSurface9> backbuffer;
        D3DSURFACE_DESC description{};
        if (FAILED(device->GetBackBuffer(0,0,D3DBACKBUFFER_TYPE_MONO,backbuffer.GetAddressOf())) ||
            FAILED(backbuffer->GetDesc(&description)) || description.Width!=73 || description.Height!=64) {
            throw std::runtime_error("Normal runtime intercepted Reset did not publish the requested backbuffer");
        }
    }
private:
    /** @brief Releases only the fixture-owned window after its device and backbuffer references have been destroyed. */
    static void Destroy(HWND window) { if (window && !DestroyWindow(window)) { std::terminate(); } }
};
