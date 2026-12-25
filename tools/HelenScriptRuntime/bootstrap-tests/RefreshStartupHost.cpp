#include <windows.h>
#include <cstdio>
#include <d3d9.h>
#include <wrl/client.h>
#include <memory>
#include <stdexcept>
#include <string>
#include "../EngineThreadFixture.h"

/** @brief Owned read/execute TEST/near-JE site returning one for rebuild and zero for skip; executed only by the owned probe. */
#pragma section(".hhrefresh", read, execute)
extern "C" __declspec(dllexport) __declspec(allocate(".hhrefresh")) const unsigned char HelenRefreshSite[17]{0x85,0xC0,0x0F,0x84,6,0,0,0,0xB8,1,0,0,0,0xC3,0x31,0xC0,0xC3};
/** @brief Native test renderer, with its device identity at the declared offset. */
unsigned Renderer[10]{0,0,0,0,22};
/** @brief Required native receiver for the current CPU or D3D scenario. */
void* ExpectedViewport = Renderer;
/** @brief Owned viewport with primary/secondary headers and six DWORD observation fields. */
unsigned Viewport[8]{};
/** @brief Owned renderer pointer slot for the native binding. */
void* RendererOwner = Renderer;
/** @brief Single viewport element retained throughout the composed operation. */
void* ViewportElement = Viewport;
/** @brief Main-image array slot used by the generic single-object binding. */
void* ViewportData = &ViewportElement;
/** @brief Exact cardinality of the fixture's viewport collection. */
int ViewportCount = 1;
/** @brief Owned method identity used for type validation, never called. */
__declspec(noinline) void TypeMethod() { throw std::runtime_error("Type evidence invoked"); }
/** @brief Immutable native type table shared by owned renderer and viewport storage. */
void (*const TypeTable[])() = {TypeMethod};
/** @brief Explicitly enables real Reset only during the hidden-window scenario. */
bool ResetEnabled = false;
/** @brief Counts actual Reset calls separately from resize entry and bridge consumption. */
unsigned Resets = 0;
/** @brief Retains the real driver result for an independent host assertion. */
HRESULT ResetResult = E_FAIL;
/** @brief Fault scenario changes the actual reset width without changing the requested viewport. */
unsigned ResetWidth = 64;
/** @brief Counts actual resize calls rather than interpreting invocation success as execution. */
unsigned Calls = 0;
/** @brief Captures the actual patched decision result. */
unsigned Decision = 0;
/** @brief Counts any wrong receiver or native stack arguments. */
unsigned ArgumentErrors = 0;
/** @brief Checks the fixed thiscall ABI against independently chosen literal inputs. */
void __cdecl CheckArguments(void* viewport, unsigned width, unsigned height, int fullscreen, int x, int y) {
    ++Calls;
    if (viewport != ExpectedViewport || width != 64 || height != 48 || fullscreen != 0 || x != -1 || y != -1) { ++ArgumentErrors; }
}
/** @brief Rebuild branch performs one real same-size windowed reset; CPU-only cases perform none. */
void __cdecl ResetAfterDecision() {
    if (!ResetEnabled || Decision != 1) { return; }
    D3DPRESENT_PARAMETERS parameters{};
    parameters.Windowed = TRUE;
    parameters.hDeviceWindow = reinterpret_cast<HWND>(Viewport[5]);
    parameters.BackBufferWidth = ResetWidth; parameters.BackBufferHeight = 48;
    parameters.BackBufferFormat = D3DFMT_A8R8G8B8; parameters.BackBufferCount = 1;
    parameters.SwapEffect = D3DSWAPEFFECT_DISCARD; parameters.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    ++Resets;
    ResetResult = reinterpret_cast<IDirect3DDevice9*>(Renderer[4])->Reset(&parameters);
}
/** @brief Supplies the inner EBP frame and renderer register to the actual installed decision site. */
__declspec(naked) void Probe() {
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        lea ebx, Renderer
        xor eax, eax
        mov edx, offset HelenRefreshSite
        call edx
        mov Decision, eax
        pop ebx
        pop ebp
        ret
    }
}
/** @brief Actual native resize surrogate, preserving the two-frame return chain and cleaning five arguments. */
extern "C" __declspec(dllexport) __declspec(naked) void HelenRefreshResize() {
    __asm {
        push ebp
        mov ebp, esp
        push [ebp+24]
        push [ebp+20]
        push [ebp+16]
        push [ebp+12]
        push [ebp+8]
        push ecx
        call CheckArguments
        add esp, 24
        call Probe
        call ResetAfterDecision
        pop ebp
        ret 20
    }
}
/** @brief Obtains the probe return address at the final CALL immediately preceding POP EBP/RET 20. */
extern "C" __declspec(dllexport) const void* __cdecl HelenRefreshReturn() {
    const auto* entry = reinterpret_cast<const unsigned char*>(&HelenRefreshResize);
    for (unsigned index = 5; index < 128; ++index) {
        if (entry[index-5] == 0xE8 && entry[index] == 0x5D && entry[index+1] == 0xC2 && entry[index+2] == 20 && entry[index+3] == 0) { return entry+index-5; }
    }
    return nullptr;
}
/** @brief Calls the generic operation in the same DLL instance that owns startup installation and TLS activation. */
extern "C" __declspec(dllimport) int __cdecl HelenRefreshInvoke(void* renderer, unsigned width, unsigned device);
/** @brief Static import causes the actual startup DLL to load before host CRT initialization. */
extern "C" __declspec(dllimport) int __cdecl HelenRefreshStartupResult();
/** @brief Captures completed installation and late-call refusal before main rather than relying on eventual scheduling. */
const int BeforeMain = HelenRefreshStartupResult();
/** @brief Fixture-only interface runs the composed native operation with descriptors for owned host state. */
extern "C" __declspec(dllimport) int __cdecl HelenRefreshDisplay(const char* thread, const char* type, const char* owner, const char* renderer);
/** @brief Converts only fixture-owned native image locations into relative descriptor text. */
std::string Rva(const void* address) { return std::to_string(reinterpret_cast<std::uintptr_t>(address)-reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))); }
/** @brief Checked destruction for the owned hidden window. */
void Destroy(HWND window) { if (window && !DestroyWindow(window)) { std::terminate(); } }
/** @brief Tests the complete composed refresh against a real windowed device without game access. */
void RunDisplay() {
    const std::unique_ptr<std::remove_pointer_t<HWND>,decltype(&Destroy)> window(
        CreateWindowExW(0,L"STATIC",L"HelenHook composed refresh",WS_POPUP,0,0,64,48,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr),Destroy);
    if (!window || IsWindowVisible(window.get())) { throw std::runtime_error("Hidden fixture window unavailable"); }
    Microsoft::WRL::ComPtr<IDirect3D9> direct;
    direct.Attach(Direct3DCreate9(D3D_SDK_VERSION));
    if (!direct) { throw std::runtime_error("Fixture D3D unavailable"); }
    D3DPRESENT_PARAMETERS parameters{};
    parameters.Windowed = TRUE; parameters.hDeviceWindow = window.get();
    parameters.BackBufferWidth = 64; parameters.BackBufferHeight = 48;
    parameters.BackBufferFormat = D3DFMT_A8R8G8B8; parameters.BackBufferCount = 1;
    parameters.SwapEffect = D3DSWAPEFFECT_DISCARD; parameters.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    Microsoft::WRL::ComPtr<IDirect3DDevice9> device;
    const HRESULT created = direct->CreateDevice(D3DADAPTER_DEFAULT,D3DDEVTYPE_HAL,window.get(),D3DCREATE_SOFTWARE_VERTEXPROCESSING,&parameters,device.GetAddressOf());
    if (FAILED(created)) { throw std::runtime_error("Fixture CreateDevice HRESULT="+std::to_string(created)); }
    Renderer[0] = reinterpret_cast<unsigned>(TypeTable); Renderer[4] = reinterpret_cast<unsigned>(device.Get());
    Viewport[0] = Renderer[0]; Viewport[1] = Renderer[0]; Viewport[2] = 64; Viewport[3] = 48;
    Viewport[5] = reinterpret_cast<unsigned>(window.get());
    ExpectedViewport = Viewport;
    helen::script::EngineThreadFixture::ThreadId = GetCurrentThreadId();
    const std::string thread = helen::script::EngineThreadFixture::Json();
    const std::string type = "{\"rva\":"+Rva(TypeTable)+",\"entries\":[{\"offset\":0,\"rva\":"+Rva(reinterpret_cast<const void*>(&TypeMethod))+"}]}";
    const std::string owner = "{\"dataRva\":"+Rva(&ViewportData)+",\"countRva\":"+Rva(&ViewportCount)+"}";
    const std::string renderer = "{\"owner\":{\"rva\":"+Rva(&RendererOwner)+"},\"vtable\":"+type+",\"byteSize\":40,\"deviceOffset\":16,\"busyOffset\":36}";
    ResetEnabled = true;
    const int result = HelenRefreshDisplay(thread.c_str(),type.c_str(),owner.c_str(),renderer.c_str());
    ResetEnabled = false;
    if (result != 1 || Resets != 1 || ResetResult != D3D_OK || Calls != 3 || ArgumentErrors != 0) { throw std::runtime_error("Composed refresh did not complete exactly one verified reset"); }
    std::puts("COMPOSED_REFRESH_RESET_PASS");
    ResetWidth = 96;
    ResetEnabled = true;
    const int changed = HelenRefreshDisplay(thread.c_str(),type.c_str(),owner.c_str(),renderer.c_str());
    ResetEnabled = false;
    if (changed != 0 || Resets != 2 || ResetResult != D3D_OK || Calls != 4 || ArgumentErrors != 0) { throw std::runtime_error("Composed refresh accepted incorrect post-reset display"); }
    std::puts("COMPOSED_REFRESH_READBACK_REFUSAL_PASS");
}
/** @brief Verifies owned startup installation without game access or visible crash UI. */
int main(int argc, char**) {
    SetErrorMode(0x8003);
    if (BeforeMain != 1 || HelenRefreshStartupResult() != 1) { std::fputs("REFRESH_STARTUP_FAILURE\n", stderr); return 1; }
#if !defined(REFRESH_HOST_REJECTED)
    if (HelenRefreshInvoke(Renderer,0,22) != 0 || Calls != 0 ||
        HelenRefreshInvoke(Renderer,0x80000000u,22) != 0 || Calls != 0 ||
        HelenRefreshInvoke(nullptr,64,22) != 0 || Calls != 0 ||
        HelenRefreshInvoke(Renderer,64,23) != 0 || Calls != 1 || Decision != 0 ||
        HelenRefreshInvoke(Renderer,64,22) != 1 || Calls != 2 || Decision != 1 || ArgumentErrors != 0) {
        std::fputs("REFRESH_INVOCATION_FAILURE\n", stderr); return 1;
    }
    Probe();
    if (Decision != 0) { std::fputs("REFRESH_ACTIVATION_LEAK\n", stderr); return 1; }
    std::puts("REFRESH_INVOCATION_PASS");
    if (argc == 2) {
        try { RunDisplay(); } catch (const std::exception& error) { std::fprintf(stderr,"%s\n",error.what()); return 1; }
    }
#else
    (void)argc;
    if (HelenRefreshInvoke(Renderer,64,22) != 0 || Calls != 0) { std::fputs("UNINSTALLED_REFRESH_CALLED\n", stderr); return 1; }
#endif
    std::puts("REFRESH_STARTUP_PASS");
    return 0;
}
