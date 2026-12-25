#include "RuntimeGraphicsDisplay.h"
#include <windows.h>
#include <d3d9.h>
#include <wrl/client.h>
#include <array>
#include <cstring>
#include <fstream>
#include <memory>
#include <stdexcept>

/** @brief Main-image startup splice invoked by the fixture's anchored resize chain. */
extern "C" int __cdecl HelenGraphicsRefreshProbe();
namespace {
/** @brief Full pack viewport extent with main-image native headers and fields. */
std::array<std::uint32_t,33> Viewport{};
/** @brief Single-element native viewport collection. */
void* ViewportElement=Viewport.data();
/** @brief Stable collection pointer required by the exact single-object binding. */
void* ViewportData=&ViewportElement;
/** @brief Collection cardinality remains absent until explicit display initialization. */
int ViewportCount=0;
/** @brief Renderer extent: immutable type header, borrowed device at offset 16 and busy field at offset 36. */
std::array<std::uint32_t,10> Renderer{};
/** @brief Main-image renderer owner slot. */
void* RendererOwner=Renderer.data();
/** @brief Pack format extent retaining the three required driver formats. */
std::array<std::uint32_t,118> Formats{};
/** @brief Borrowed device lives only inside the Run scope. */
IDirect3DDevice9* Device=nullptr;
/** @brief Borrowed window lives longer than the device. */
HWND Window=nullptr;
/** @brief Checks optimized fixture behavior without introducing runtime fallbacks. */
void Require(bool value) { if (!value) { throw std::runtime_error("Normal runtime display fixture invariant failed"); } }
/** @brief Immutable native type evidence is never called. */
__declspec(noinline) int Method() { throw std::runtime_error("Display type evidence was invoked"); }
/** @brief Shared readonly table for both viewport headers and the renderer. */
int (*const Table[])()={&Method};
/** @brief Converts only owned main-image addresses into ASLR-independent fixture descriptors. */
std::string Rva(std::uintptr_t address) { return std::to_string(address-reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))); }
/** @brief Reads a required complete pack descriptor. */
std::string Read(const std::filesystem::path& path) {
    std::ifstream stream(path,std::ios::binary); Require(stream.is_open());
    const std::string result((std::istreambuf_iterator<char>(stream)),std::istreambuf_iterator<char>()); Require(!stream.bad()); return result;
}
/** @brief Requires exact resize arguments and performs a real driver reset through the normal runtime's interception. */
__declspec(noinline) void __fastcall Resize(void* viewport,void*,unsigned width,unsigned height,int fullscreen,int x,int y) {
    Require(viewport==Viewport.data() && Device && Window && (fullscreen==0 || fullscreen==1) && width>0 && height>0 && x==-1 && y==-1);
    if (fullscreen) { ShowWindow(Window,SW_SHOW); SetForegroundWindow(Window); }
    D3DPRESENT_PARAMETERS parameters{};
    parameters.Windowed=fullscreen==0; parameters.hDeviceWindow=Window; parameters.BackBufferWidth=width; parameters.BackBufferHeight=height;
    parameters.BackBufferFormat=D3DFMT_A8R8G8B8; parameters.BackBufferCount=1; parameters.SwapEffect=D3DSWAPEFFECT_DISCARD;
    parameters.PresentationInterval=D3DPRESENT_INTERVAL_IMMEDIATE;
    Require(SUCCEEDED(Device->Reset(&parameters))); Viewport[19]=width; Viewport[20]=height; Viewport[22]=static_cast<unsigned>(fullscreen);
    if (!fullscreen) { ShowWindow(Window,SW_HIDE); }
}
/** @brief Supplies the owned renderer register and inner frame to the normal DLL's installed refresh decision. */
__declspec(naked) void RefreshDecision() {
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        lea ebx, Renderer
        xor eax, eax
        call HelenGraphicsRefreshProbe
        pop ebx
        pop ebp
        ret
    }
}
/** @brief Preserves the declared two-frame return chain before forwarding the unchanged resize ABI. */
__declspec(naked) void AnchoredResize() {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        call RefreshDecision
        pop ecx
        push [ebp+24]
        push [ebp+20]
        push [ebp+16]
        push [ebp+12]
        push [ebp+8]
        call Resize
        pop ebp
        ret 20
    }
}
/** @brief Resolves the unique compiled probe-return sequence; ambiguity or missing bytes rejects descriptor creation. */
std::uintptr_t RefreshReturn() {
    const auto* entry=reinterpret_cast<const unsigned char*>(&AnchoredResize);
    std::uintptr_t returned=0;
    for (unsigned index=5; index<64; ++index) {
        if (entry[index-5]==0xe8 && entry[index]==0x59 && entry[index+1]==0xff && entry[index+2]==0x75 && entry[index+3]==0x18) {
            Require(returned==0); returned=reinterpret_cast<std::uintptr_t>(entry+index);
        }
    }
    Require(returned!=0); return returned;
}
/** @brief Pins the fixture's compiled anchored resize entry without patching or executing it. */
std::string ResizeCode() {
    const auto address=reinterpret_cast<std::uintptr_t>(&AnchoredResize);
    std::array<unsigned char,16> bytes; std::memcpy(bytes.data(),reinterpret_cast<const void*>(address),bytes.size());
    std::string hex;
    for (unsigned char value : bytes) { hex+="0123456789abcdef"[value>>4]; hex+="0123456789abcdef"[value&15]; }
    return "{\"rva\":"+Rva(address)+",\"expectedBytes\":\""+hex+"\"}";
}
/** @brief Releases only the hidden fixture window after its COM resources have been released. */
void Destroy(HWND window) { if (window && !DestroyWindow(window)) { std::terminate(); } }
/** @brief Clears borrowed identities on both successful and exceptional callback completion. */
void Clear() { ViewportCount=0; Renderer[4]=0; Device=nullptr; Window=nullptr; }
}
std::map<std::string,std::string> RuntimeGraphicsDisplay::Describe(const std::filesystem::path& definitions) {
    const std::string type="{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(Table))+",\"entries\":[{\"offset\":0,\"rva\":"+
        Rva(reinterpret_cast<std::uintptr_t>(&Method))+"}]}";
    const auto site=reinterpret_cast<std::uintptr_t>(&HelenGraphicsRefreshProbe)-reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    const std::string refresh="{\"site\":{\"rva\":"+std::to_string(site)+",\"expectedBytes\":\"85c00f8406000000\"},\"skipRva\":"+
        std::to_string(site+14)+",\"rebuildRva\":"+std::to_string(site+8)+",\"deviceOffset\":16,\"returnRvas\":["+
        Rva(RefreshReturn())+"],\"frameOffsets\":[4,16]}";
    return {{"viewportOwner","{\"dataRva\":"+Rva(reinterpret_cast<std::uintptr_t>(&ViewportData))+",\"countRva\":"+Rva(reinterpret_cast<std::uintptr_t>(&ViewportCount))+"}"},
        {"viewportPrimaryType",type},{"viewportSecondaryType",type},{"viewportLayout",Read(definitions/"viewport-fields.json")},
        {"viewportObservation",Read(definitions/"viewport-observation.json")},
        {"rendererObservation","{\"owner\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&RendererOwner))+"},\"vtable\":"+type+",\"byteSize\":40,\"deviceOffset\":16,\"busyOffset\":36}"},
        {"resize",ResizeCode()},{"refresh",refresh},{"formatSource","{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(Formats.data()))+"}"},
        {"formatLayout",Read(definitions/"renderer-format-fields.json")}};
}
void RuntimeGraphicsDisplay::QueueDraw() {
    Require(Device && Window && Renderer[9]==0);
    Renderer[9]=static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Viewport.data()));
}
void RuntimeGraphicsDisplay::FinishDraw() {
    Require(Device && Window);
    Renderer[9]=0;
}
void RuntimeGraphicsDisplay::Run(void (&exercise)()) {
    Require(!Device && !Window && ViewportCount==0);
    const std::unique_ptr<std::remove_pointer_t<HWND>,decltype(&Destroy)> window(
        CreateWindowExW(0,L"STATIC",L"Helen normal graphics scene",WS_POPUP,0,0,64,64,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr),Destroy);
    Require(window && !IsWindowVisible(window.get()));
    Microsoft::WRL::ComPtr<IDirect3D9> direct; direct.Attach(Direct3DCreate9(D3D_SDK_VERSION)); Require(direct!=nullptr);
    D3DDISPLAYMODE desktop{}; Require(SUCCEEDED(direct->GetAdapterDisplayMode(D3DADAPTER_DEFAULT,&desktop)));
    D3DPRESENT_PARAMETERS parameters{};
    parameters.Windowed=TRUE; parameters.hDeviceWindow=window.get(); parameters.BackBufferWidth=64; parameters.BackBufferHeight=64;
    parameters.BackBufferFormat=D3DFMT_A8R8G8B8; parameters.BackBufferCount=1; parameters.SwapEffect=D3DSWAPEFFECT_DISCARD;
    parameters.PresentationInterval=D3DPRESENT_INTERVAL_IMMEDIATE;
    Microsoft::WRL::ComPtr<IDirect3DDevice9> device;
    Require(SUCCEEDED(direct->CreateDevice(D3DADAPTER_DEFAULT,D3DDEVTYPE_HAL,window.get(),D3DCREATE_SOFTWARE_VERTEXPROCESSING,&parameters,device.GetAddressOf())));
    Renderer[0]=static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Table));
    Renderer[4]=static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(device.Get()));
    Viewport[0]=Renderer[0]; Viewport[1]=Renderer[0]; Viewport[19]=64; Viewport[20]=64;
    Viewport[24]=static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(window.get()));
    Formats[0]=D3DFMT_A8R8G8B8; Formats[72]=D3DFMT_D24S8; Formats[117]=D3DFMT_G16R16F;
    Window=window.get(); Device=device.Get(); ViewportCount=1;
    try { exercise(); } catch (...) { device.Reset(); Clear(); throw; }
    Verify(64,64,false);
    device.Reset();
    D3DDISPLAYMODE restored{}; Require(SUCCEEDED(direct->GetAdapterDisplayMode(D3DADAPTER_DEFAULT,&restored)));
    Require(restored.Width==desktop.Width && restored.Height==desktop.Height && restored.Format==desktop.Format && restored.RefreshRate==desktop.RefreshRate);
    Clear();
}
SIZE RuntimeGraphicsDisplay::FullscreenSize() {
    Require(Device && Window);
    Microsoft::WRL::ComPtr<IDirect3D9> direct; Require(SUCCEEDED(Device->GetDirect3D(direct.GetAddressOf())));
    D3DDISPLAYMODE desktop{}; Require(SUCCEEDED(direct->GetAdapterDisplayMode(D3DADAPTER_DEFAULT,&desktop)));
    const UINT count=direct->GetAdapterModeCount(D3DADAPTER_DEFAULT,desktop.Format);
    for (UINT index=0; index<count; ++index) {
        D3DDISPLAYMODE mode{}; Require(SUCCEEDED(direct->EnumAdapterModes(D3DADAPTER_DEFAULT,desktop.Format,index,&mode)));
        if (mode.Width==desktop.Width && mode.Height==desktop.Height) {
            return SIZE{static_cast<LONG>(mode.Width),static_cast<LONG>(mode.Height)};
        }
    }
    throw std::runtime_error("Current desktop dimensions are not an advertised fullscreen mode");
}
void RuntimeGraphicsDisplay::Verify(unsigned width,unsigned height,bool vsync,bool fullscreen) {
    Require(Device && Window && ViewportCount==1);
    Microsoft::WRL::ComPtr<IDirect3DSurface9> surface;
    Require(SUCCEEDED(Device->GetBackBuffer(0,0,D3DBACKBUFFER_TYPE_MONO,surface.GetAddressOf())));
    D3DSURFACE_DESC description{};
    Require(SUCCEEDED(surface->GetDesc(&description)) && description.Width==width && description.Height==height);
    Microsoft::WRL::ComPtr<IDirect3DSwapChain9> chain;
    Require(SUCCEEDED(Device->GetSwapChain(0,chain.GetAddressOf())));
    D3DPRESENT_PARAMETERS parameters{};
    Require(SUCCEEDED(chain->GetPresentParameters(&parameters)) && (parameters.Windowed==FALSE)==fullscreen && parameters.hDeviceWindow==Window);
    Require(parameters.PresentationInterval==(vsync ? D3DPRESENT_INTERVAL_ONE : D3DPRESENT_INTERVAL_IMMEDIATE));
}
