#include "X86RendererBinding.h"
#include "X86ViewportRefresh.h"
#if defined(HELEN_TEST_RENDERER_VSYNC)
#include "X86RendererVsync.h"
#include "GraphicsCaptureFixture.h"
#include "X86DisplayApplication.h"
#include "FullGraphicsTransactionFixture.h"
#include <HelenHook/D3d9TextureReplacementHookSet.h>
#endif
#include "X86ViewportBinding.h"
#include "EngineThreadFixture.h"
#include "MainImagePayloadBinding.h"
#include "LiveProfileReader.h"
#include <HelenHook/JsonParser.h>
#include <algorithm>
#include <windows.h>
#include <wrl/client.h>
#include <array>
#include <cstring>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <thread>

#if defined(HELEN_TEST_BATMAN_GRAPHICS_WORKER)
/** @brief Fixture-owned TEST/JE splice; normal zero skips, while a verified activation selects rebuild. */
#pragma section(".hhrefresh",read,execute)
extern "C" __declspec(dllexport) __declspec(allocate(".hhrefresh")) const unsigned char HelenGraphicsRefreshSite[17]{
    0x85,0xc0,0x0f,0x84,6,0,0,0,0xb8,1,0,0,0,0xc3,0x31,0xc0,0xc3};
/** @brief Static import owns the shared refresh runtime before the executable entry handoff. */
extern "C" __declspec(dllimport) int __cdecl HelenGraphicsRefreshReady();
#endif

namespace {
/** @brief Fixture type method is evidence only; invocation is forbidden. */
__declspec(noinline) int Method() { throw std::runtime_error("Renderer type method invoked"); }
/** @brief Read-only fixture type table. */
int (*const Table[])() = {&Method};
/** @brief Fixture-owned renderer storage with the legacy extent and field offsets. */
std::array<std::byte,40> Object{};
/** @brief Main-image pointer slot for the owned renderer. */
void* Owner = Object.data();
/** @brief Independent owned viewport, using the actual pack layout. */
std::array<std::byte,132> Viewport{};
/** @brief Single-element viewport array and its main-image pointer/cardinality slots. */
void* ViewportElement = Viewport.data();
/** @brief Main-image viewport array pointer slot. */
void* ViewportData = &ViewportElement;
/** @brief Exactly one owned viewport is present. */
std::int32_t ViewportCount = 1;
/** @brief Owned main-image format storage tests capture through the actual pack layout. */
std::array<std::byte,472> FormatStorage{};
#if defined(HELEN_TEST_RENDERER_VSYNC)
/** @brief Borrowed real fixture device remains owned by Run throughout display calls. */
IDirect3DDevice9* DisplayDevice=nullptr;
/** @brief Existing hidden fixture window used by the fixed resize ABI. */
HWND DisplayWindow=nullptr;
/** @brief Counts explicit fixture resize calls, excluding other primitive tests. */
unsigned DisplayCalls=0;
/** @brief Counts barriers after completed explicit fixture resize calls. */
unsigned DisplayFlushes=0;
/** @brief Produces an actual backbuffer different from the requested viewport for post-reset refusal testing. */
bool DisplayWrongSize=false;
#endif
/** @brief Keeps native tests active in Release builds. */
void Require(bool value) { if (!value) { throw std::runtime_error("Renderer binding fixture failed"); } }
/** @brief Reports exact driver failures to the console instead of dialogs or capability fallbacks. */
void RequireSuccess(HRESULT result) {
    if (FAILED(result)) { std::cerr << "D3D HRESULT=" << std::hex << static_cast<unsigned long>(result) << '\n'; throw std::runtime_error("D3D fixture query failed"); }
}
/** @brief Checked cleanup for the fixture's hidden window. */
void Destroy(HWND window) { if (window && !DestroyWindow(window)) { std::terminate(); } }
/** @brief Stores DWORD data in owned fixture bytes only. */
void Write(std::size_t offset, std::uintptr_t value) {
    const std::uint32_t bits = static_cast<std::uint32_t>(value);
    std::memcpy(Object.data()+offset,&bits,sizeof(bits));
}
/** @brief Stores independently selected viewport fields in owned bytes only. */
void WriteViewport(std::size_t offset, std::uintptr_t value) {
    const std::uint32_t bits = static_cast<std::uint32_t>(value);
    std::memcpy(Viewport.data()+offset,&bits,sizeof(bits));
}
#if defined(HELEN_TEST_RENDERER_VSYNC)
/** @brief Fixed viewport resize ABI performs one real windowed device reset while preserving the fixture HWND. */
__declspec(noinline) void __fastcall DisplayResize(void* viewport,void*,unsigned width,unsigned height,int fullscreen,int x,int y) {
    Require(viewport==Viewport.data() && fullscreen==0 && x==-1 && y==-1);
    ++DisplayCalls;
    D3DPRESENT_PARAMETERS parameters{};
    parameters.Windowed=TRUE; parameters.hDeviceWindow=DisplayWindow;
    parameters.BackBufferWidth=DisplayWrongSize ? width-1 : width; parameters.BackBufferHeight=height;
    parameters.BackBufferFormat=D3DFMT_A8R8G8B8; parameters.BackBufferCount=1;
    parameters.SwapEffect=D3DSWAPEFFECT_DISCARD; parameters.PresentationInterval=D3DPRESENT_INTERVAL_IMMEDIATE;
    RequireSuccess(DisplayDevice->Reset(&parameters));
    WriteViewport(76,width); WriteViewport(80,height);
}
#if defined(HELEN_TEST_BATMAN_GRAPHICS_WORKER)
/** @brief Supplies the exact fixture renderer register and inner stack frame to the installed decision bridge. */
__declspec(naked) void GraphicsRefreshProbe() {
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        lea ebx, Object
        xor eax, eax
        mov edx, offset HelenGraphicsRefreshSite
        call edx
        pop ebx
        pop ebp
        ret
    }
}
/** @brief Preserves a literal two-frame return chain and forwards the approved resize to the real hidden device. */
__declspec(naked) void GraphicsRefreshResize() {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        call GraphicsRefreshProbe
        pop ecx
        push [ebp+24]
        push [ebp+20]
        push [ebp+16]
        push [ebp+12]
        push [ebp+8]
        call DisplayResize
        pop ebp
        ret 20
    }
}
/** @brief Locates the single probe-return instruction using its exact following argument-forwarding sequence. */
const void* GraphicsRefreshReturn() {
    const auto* entry=reinterpret_cast<const unsigned char*>(&GraphicsRefreshResize);
    for (unsigned index=5; index<64; ++index) {
        if (entry[index-5]==0xe8 && entry[index]==0x59 && entry[index+1]==0xff && entry[index+2]==0x75 && entry[index+3]==0x18) {
            return entry+index;
        }
    }
    return nullptr;
}
/** @brief Declares the same owned splice and stack contract installed by the startup DLL. */
std::string GraphicsRefreshJson() {
    const auto base=reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    const auto site=reinterpret_cast<std::uintptr_t>(HelenGraphicsRefreshSite)-base;
    const auto returned=reinterpret_cast<std::uintptr_t>(GraphicsRefreshReturn());
    Require(returned!=0 && HelenGraphicsRefreshReady()==1);
    return "{\"site\":{\"rva\":"+std::to_string(site)+",\"expectedBytes\":\"85c00f8406000000\"},\"skipRva\":"+
        std::to_string(site+14)+",\"rebuildRva\":"+std::to_string(site+8)+",\"deviceOffset\":16,\"returnRvas\":["+
        std::to_string(returned-base)+"],\"frameOffsets\":[4,16]}";
}
#endif
/** @brief Enforces a completed explicit resize before each fixture rendering barrier. */
__declspec(noinline) void __cdecl DisplayFlush() { Require(DisplayCalls==DisplayFlushes+1); ++DisplayFlushes; }
/** @brief Declares exact compiled fixture entry bytes for production ABI resolvers. */
std::string DisplayJson(std::uintptr_t address) {
    std::array<unsigned char,16> bytes;
    std::memcpy(bytes.data(),reinterpret_cast<const void*>(address),bytes.size());
    std::string hex;
    for (unsigned char value : bytes) { hex+="0123456789abcdef"[value>>4]; hex+="0123456789abcdef"[value&15]; }
    return "{\"rva\":"+
        std::to_string(address-reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr)))+",\"expectedBytes\":\""+hex+"\"}";
}
/** @brief Parses the same fixture-owned code evidence used by the owned recipe execution test. */
helen::script::MainImageCodeBinding DisplayCode(std::uintptr_t address) {
    return helen::script::MainImageCodeBinding::Parse(DisplayJson(address));
}
#endif
/** @brief Reads one explicit bounded descriptor from the supplied pack directory. */
std::string Read(const std::string& path) {
    std::ifstream file(path,std::ios::binary | std::ios::ate);
    Require(static_cast<bool>(file));
    const auto size = file.tellg();
    Require(size > 0 && size <= 32768);
    std::string result(static_cast<std::size_t>(size),'\0');
    file.seekg(0);
    Require(static_cast<bool>(file.read(result.data(),size)));
    return result;
}
/** @brief Verifies actual format metadata against independent legacy locations and exercises its readonly fields. */
helen::script::Int32PayloadLayout FormatLayout(const std::string& directory) {
    using namespace helen::script;
    const auto layout = Int32PayloadLayout::Parse(Read(directory+"/renderer-format-fields.json"));
    const auto source = Read(directory+"/renderer-format-source.json");
    const auto root = helen::JsonParser::Parse(source);
    Require(root.has_value() && LiveProfileReader::Integer(*root,"rva",1,4294967295.0) == 35497920);
    (void)MainImagePayloadBinding::Parse(source,layout,EngineThreadFixture::Binding());
    Require(layout.ByteSize == 472);
    const std::array<std::size_t,3> offsets{0,288,468};
    const std::array<D3DFORMAT,3> expected{D3DFMT_A8R8G8B8,D3DFMT_D24S8,D3DFMT_G16R16F};
    for (std::uint32_t index = 0; index < 3; ++index) {
        const auto& field = layout.RequireField(index);
        Require(field.Offset == offsets[index] && !field.Writable);
        const auto value = static_cast<std::int32_t>(expected[index]);
        std::memcpy(FormatStorage.data()+offsets[index],&value,sizeof(value));
        Require(layout.Read(FormatStorage,index) == value);
        bool rejected = false;
        try { (void)layout.Build(FormatStorage,std::array<Int32PayloadEdit,1>{Int32PayloadEdit(index,0)}); }
        catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
    return layout;
}
/** @brief Constructs fixture metadata using actual process-relative slots and read-only table identity. */
std::string Descriptor() {
    const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    return "{\"owner\":{\"rva\":"+std::to_string(reinterpret_cast<std::uintptr_t>(&Owner)-base)+
        "},\"vtable\":{\"rva\":"+std::to_string(reinterpret_cast<std::uintptr_t>(Table)-base)+
        ",\"entries\":[{\"offset\":0,\"rva\":"+std::to_string(reinterpret_cast<std::uintptr_t>(&Method)-base)+
        "}]},\"byteSize\":40,\"deviceOffset\":16,\"busyOffset\":36}";
}
/** @brief Produces one malformed descriptor without changing pack files or live memory. */
std::string Replace(std::string text, std::string_view before, std::string_view after) {
    const auto position = text.find(before);
    Require(position != std::string::npos);
    text.replace(position,before.size(),after);
    return text;
}
/** @brief Runs owned renderer checks against a real hidden windowed Direct3D device; never loads the game. */
void Run(const std::string& directory) {
    using namespace helen::script;
    const auto formatLayout = FormatLayout(directory);
#if defined(_M_IX86)
    EngineThreadFixture::ThreadId = GetCurrentThreadId();
    EngineThreadFixture::Initialized = 0;
    const auto binding = X86RendererBinding::Parse(Descriptor(),EngineThreadFixture::Binding());
    (void)X86RendererBinding::Parse(Read(directory+"/renderer-observation.json"),EngineThreadFixture::Binding());
    for (const std::string& invalid : {
        std::string("{}"),std::string(16385,' '),
        Replace(Descriptor(),"\"byteSize\":40","\"byteSize\":65537"),
        Replace(Descriptor(),"\"deviceOffset\":16","\"deviceOffset\":0"),
        Replace(Descriptor(),"\"deviceOffset\":16","\"deviceOffset\":5"),
        Replace(Descriptor(),"\"deviceOffset\":16","\"deviceOffset\":36"),
        Replace(Descriptor(),"\"deviceOffset\":16","\"deviceOffset\":40"),
        Replace(Descriptor(),"\"busyOffset\":36","\"busyOffset\":40"),
        Replace(Descriptor(),"\"busyOffset\":36","\"busyOffset\":null")}) {
        bool rejected = false;
        try { (void)X86RendererBinding::Parse(invalid,EngineThreadFixture::Binding()); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
    bool uninitialized = false;
    try { (void)binding.Capture(); } catch (const std::runtime_error&) { uninitialized = true; }
    Require(uninitialized);
    EngineThreadFixture::Initialized = 1;
#if defined(HELEN_TEST_RENDERER_VSYNC)
    helen::D3d9TextureReplacementHookSet hooks(true,false,false,{},{});
    Require(hooks.Install());
#endif
    const std::unique_ptr<std::remove_pointer_t<HWND>,decltype(&Destroy)> window(
        CreateWindowExW(0,L"STATIC",L"HelenHook renderer fixture",WS_POPUP,0,0,64,64,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr),Destroy);
    Require(window.get() != nullptr && !IsWindowVisible(window.get()));
    Microsoft::WRL::ComPtr<IDirect3D9> direct;
    direct.Attach(Direct3DCreate9(D3D_SDK_VERSION));
    Require(direct.Get() != nullptr);
    D3DPRESENT_PARAMETERS parameters{};
    parameters.Windowed = TRUE; parameters.hDeviceWindow = window.get();
    parameters.BackBufferWidth = 64; parameters.BackBufferHeight = 64;
    parameters.BackBufferFormat = D3DFMT_A8R8G8B8; parameters.BackBufferCount = 1;
    parameters.SwapEffect = D3DSWAPEFFECT_DISCARD; parameters.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    Microsoft::WRL::ComPtr<IDirect3DDevice9> device;
    RequireSuccess(direct->CreateDevice(D3DADAPTER_DEFAULT,D3DDEVTYPE_HAL,window.get(),D3DCREATE_SOFTWARE_VERTEXPROCESSING,
        &parameters,device.GetAddressOf()));
    Write(0,reinterpret_cast<std::uintptr_t>(Table));
    Write(16,reinterpret_cast<std::uintptr_t>(device.Get()));
    const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    const std::string type = "{\"rva\":"+std::to_string(reinterpret_cast<std::uintptr_t>(Table)-base)+
        ",\"entries\":[{\"offset\":0,\"rva\":"+std::to_string(reinterpret_cast<std::uintptr_t>(&Method)-base)+"}]}";
    const X86WindowObjectBinding windowBinding(
        X86SingleObjectBinding::Parse("{\"dataRva\":"+std::to_string(reinterpret_cast<std::uintptr_t>(&ViewportData)-base)+
            ",\"countRva\":"+std::to_string(reinterpret_cast<std::uintptr_t>(&ViewportCount)-base)+"}",EngineThreadFixture::Binding()),
        X86VtableBinding::Parse(type),Int32PayloadLayout::Parse(Read(directory+"/viewport-fields.json")),3);
    const auto viewportBinding = X86ViewportBinding::Parse(windowBinding,X86VtableBinding::Parse(type),Read(directory+"/viewport-observation.json"));
    WriteViewport(0,reinterpret_cast<std::uintptr_t>(Table)); WriteViewport(4,reinterpret_cast<std::uintptr_t>(Table));
    WriteViewport(76,64); WriteViewport(80,64); WriteViewport(96,reinterpret_cast<std::uintptr_t>(window.get()));
    const auto viewport = viewportBinding.Capture();
    Require(binding.CaptureForViewport(viewportBinding,viewport).Presentation.BackBufferWidth == 64);
    // Windowed renderers may retain allocation capacity after either or both axes shrink.
    for (const auto& size : std::array<SIZE,3>{SIZE{48,64},SIZE{64,48},SIZE{48,48}}) {
        WriteViewport(76,size.cx); WriteViewport(80,size.cy);
        Require(binding.CaptureForViewport(viewportBinding,viewportBinding.Capture()).Presentation.BackBufferWidth == 64);
    }
    WriteViewport(76,64); WriteViewport(80,64);
    const std::unique_ptr<std::remove_pointer_t<HWND>,decltype(&Destroy)> otherWindow(
        CreateWindowExW(0,L"STATIC",L"HelenHook other viewport",WS_POPUP,0,0,64,64,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr),Destroy);
    Require(otherWindow.get() != nullptr && !IsWindowVisible(otherWindow.get()));
    WriteViewport(96,reinterpret_cast<std::uintptr_t>(otherWindow.get()));
    const auto wrongWindow = viewportBinding.Capture();
    bool windowRejected = false;
    try { (void)binding.CaptureForViewport(viewportBinding,wrongWindow); } catch (const std::runtime_error&) { windowRejected = true; }
    WriteViewport(96,reinterpret_cast<std::uintptr_t>(window.get()));
    Require(windowRejected);
    for (std::size_t offset : {76u,80u,88u}) {
        WriteViewport(offset,offset == 88 ? 1 : 65);
        const auto mismatched = viewportBinding.Capture();
        bool rejected = false;
        try { (void)binding.CaptureForViewport(viewportBinding,mismatched); } catch (const std::runtime_error&) { rejected = true; }
        Require(rejected);
        WriteViewport(offset,offset == 88 ? 0 : 64);
    }
    const auto snapshot = binding.Capture();
    const auto refreshDefinition = X86RefreshDefinition::Parse(Read(directory+"/same-size-refresh.json"));
    const X86ViewportRefresh refresh(viewportBinding,binding,refreshDefinition,
        MainImageCodeBinding::Parse("{\"rva\":"+std::to_string(reinterpret_cast<std::uintptr_t>(&Method)-base)+",\"expectedBytes\":\"cc\"}"),EngineThreadFixture::Binding());
    bool uninstalledRefresh = false;
    try { refresh.RequireReady(viewport,snapshot); } catch (const std::logic_error&) { uninstalledRefresh = true; }
    Require(uninstalledRefresh);
    refresh.VerifyDisplay(viewport,snapshot);
    bool invocationRefused = false;
    try { refresh.Invoke(viewport,snapshot); } catch (const std::logic_error&) { invocationRefused = true; }
    Require(invocationRefused);
    bool wrongRefreshLayout = false;
    try {
        const auto mismatched = X86RefreshDefinition::Parse(Replace(Read(directory+"/same-size-refresh.json"),"\"deviceOffset\": 16","\"deviceOffset\": 20"));
        (void)X86ViewportRefresh(viewportBinding,binding,mismatched,
            MainImageCodeBinding::Parse("{\"rva\":1,\"expectedBytes\":\"cc\"}"),EngineThreadFixture::Binding());
    } catch (const std::invalid_argument&) { wrongRefreshLayout = true; }
    Require(wrongRefreshLayout);
    Require(snapshot.Presentation.BackBufferWidth == 64 && snapshot.Presentation.BackBufferHeight == 64 && snapshot.Presentation.Windowed);
    binding.RequireIdentity(snapshot);
#if defined(HELEN_TEST_RENDERER_VSYNC)
    const X86RendererVsync vsync(binding);
    vsync.RequireReady(snapshot);
    Require(!vsync.ReadEnabled(snapshot));
    vsync.Publish(snapshot,true);
    bool notApplied = false;
    try { vsync.Verify(snapshot,true); } catch (const std::runtime_error&) { notApplied = true; }
    Require(notApplied);
    RequireSuccess(device->Reset(&parameters));
    vsync.Verify(snapshot,true);
    Owner = nullptr;
    bool stalePolicy = false;
    try { vsync.Publish(snapshot,false); } catch (const std::runtime_error&) { stalePolicy = true; }
    Owner = Object.data();
    Require(stalePolicy && hooks.PresentationPolicy().GetVsyncOverride() == helen::D3d9VsyncOverride::ForceOn);
    bool wrongThread = false;
    std::thread foreignPublisher([&] {
        try { vsync.Publish(snapshot,false); } catch (const std::runtime_error&) { wrongThread = true; }
    });
    foreignPublisher.join();
    Require(wrongThread && hooks.PresentationPolicy().GetVsyncOverride() == helen::D3d9VsyncOverride::ForceOn);
    vsync.Publish(snapshot,false);
    RequireSuccess(device->Reset(&parameters));
    vsync.Verify(snapshot,false);
    GraphicsCaptureFixture::Run(viewportBinding,binding,vsync,Read(directory+"/settings-payload.json"),Read(directory+"/state-sources.json"),
        Read(directory+"/state-codec.json"),Read(directory+"/config-fields.json"));
#endif
    const auto modes = binding.EnumerateFullscreenModes(snapshot);
    for (std::size_t index = 0; index < modes.size(); ++index) {
        Require(modes[index].Width > 0 && modes[index].Height > 0);
        for (std::size_t otherIndex = 0; otherIndex < index; ++otherIndex) { Require(!(modes[index] == modes[otherIndex])); }
        binding.RequireDisplayTarget(snapshot,modes[index].Width,modes[index].Height,1);
    }
    binding.RequireDisplayTarget(snapshot,73,59,0);
    for (int invalid : {-1,0}) {
        bool invalidSize = false;
        try { binding.RequireDisplayTarget(snapshot,invalid,59,0); } catch (const std::invalid_argument&) { invalidSize = true; }
        Require(invalidSize);
    }
    bool unsupportedMode = false;
    try { binding.RequireDisplayTarget(snapshot,2147483647,2147483647,1); } catch (const std::invalid_argument&) { unsupportedMode = true; }
    Require(unsupportedMode);
    bool invalidFullscreen = false;
    try { binding.RequireDisplayTarget(snapshot,64,64,2); } catch (const std::invalid_argument&) { invalidFullscreen = true; }
    Require(invalidFullscreen);
    const auto formatBinding = MainImagePayloadBinding::Parse("{\"rva\":"+
        std::to_string(reinterpret_cast<std::uintptr_t>(FormatStorage.data())-base)+"}",formatLayout,EngineThreadFixture::Binding());
    const auto formatBytes = formatBinding.Capture();
#if defined(HELEN_TEST_RENDERER_VSYNC)
    DisplayDevice=device.Get(); DisplayWindow=window.get();
    const X86ViewportResize displayResize(viewportBinding,DisplayCode(reinterpret_cast<std::uintptr_t>(&DisplayResize)),EngineThreadFixture::Binding());
    const X86RenderingFlush displayFlush(DisplayCode(reinterpret_cast<std::uintptr_t>(&DisplayFlush)),EngineThreadFixture::Binding());
    const X86DisplayApplication display(viewportBinding,binding,vsync,displayResize,refresh,displayFlush,formatBinding,{0,1,2});
    const D3d9DisplayRequest larger(73,59,0,true,1,true,false);
    display.RequireReady(viewport,snapshot,larger);
    Require(DisplayCalls==0 && DisplayFlushes==0 && !vsync.ReadEnabled(snapshot));
    display.Apply(viewport,snapshot,larger);
    Require(DisplayCalls==1 && DisplayFlushes==1 && vsync.ReadEnabled(snapshot));
    const auto largerViewport=viewportBinding.Capture();
    const auto largerRenderer=binding.CaptureForViewport(viewportBinding,largerViewport);
    display.Apply(largerViewport,largerRenderer,D3d9DisplayRequest(64,64,0,false,1,true,false));
    Require(DisplayCalls==2 && DisplayFlushes==2 && !vsync.ReadEnabled(snapshot));
    bool refreshRefused=false;
    try { display.RequireReady(viewport,snapshot,D3d9DisplayRequest(64,64,0,true,1,true,false)); }
    catch (const std::logic_error&) { refreshRefused=true; }
    Require(refreshRefused && DisplayCalls==2 && hooks.PresentationPolicy().GetVsyncOverride()==helen::D3d9VsyncOverride::ForceOff);
    display.Apply(viewport,snapshot,D3d9DisplayRequest(64,64,0,false,1,false,false));
    Require(DisplayCalls==2 && DisplayFlushes==2);
    // Stock settings may already have produced the selected VSync value before the explicit display phase.
    display.RequireReady(viewport,snapshot,D3d9DisplayRequest(73,59,0,false,1,true,false));
    Require(DisplayCalls==2 && DisplayFlushes==2);
    DisplayWrongSize=true;
    bool wrongBackbuffer=false;
    try { display.Apply(viewport,snapshot,D3d9DisplayRequest(75,61,0,false,1,false,false)); }
    catch (const std::runtime_error&) { wrongBackbuffer=true; }
    Require(wrongBackbuffer && DisplayCalls==3 && DisplayFlushes==3);
    DisplayWrongSize=false;
    RequireSuccess(device->Reset(&parameters));
    WriteViewport(76,64); WriteViewport(80,64);
    bool sampleSupport=true;
    for (D3DFORMAT format : {D3DFMT_A8R8G8B8,D3DFMT_D24S8,D3DFMT_G16R16F}) {
        DWORD quality=0;
        const HRESULT result=direct->CheckDeviceMultiSampleType(D3DADAPTER_DEFAULT,D3DDEVTYPE_HAL,format,TRUE,static_cast<D3DMULTISAMPLE_TYPE>(3),&quality);
        sampleSupport=sampleSupport && SUCCEEDED(result) && quality>0;
    }
    bool approvedSamples=true;
    try { display.RequireReady(viewport,snapshot,D3d9DisplayRequest(73,59,0,false,3,false,true)); }
    catch (const std::runtime_error&) { approvedSamples=false; }
    Require(approvedSamples==sampleSupport && DisplayCalls==3 && DisplayFlushes==3);
    std::cout<<"X86_DISPLAY_APPLICATION_PASS\n";
    FullGraphicsTransactionFixture::Run(viewportBinding,binding,vsync,display,ViewportCount,{
        {"viewportOwner","{\"dataRva\":"+std::to_string(reinterpret_cast<std::uintptr_t>(&ViewportData)-base)+
            ",\"countRva\":"+std::to_string(reinterpret_cast<std::uintptr_t>(&ViewportCount)-base)+"}"},
        {"viewportPrimaryType",type},{"viewportSecondaryType",type},
        {"viewportLayout",Read(directory+"/viewport-fields.json")},
        {"viewportObservation",Read(directory+"/viewport-observation.json")},
        {"rendererObservation",Descriptor()},
#if defined(HELEN_TEST_BATMAN_GRAPHICS_WORKER)
        {"resize",DisplayJson(reinterpret_cast<std::uintptr_t>(&GraphicsRefreshResize))},
        {"refresh",GraphicsRefreshJson()},
#else
        {"resize",DisplayJson(reinterpret_cast<std::uintptr_t>(&DisplayResize))},
        {"refresh",Read(directory+"/same-size-refresh.json")},
#endif
        {"formatSource","{\"rva\":"+std::to_string(reinterpret_cast<std::uintptr_t>(FormatStorage.data())-base)+"}"},
        {"formatLayout",Read(directory+"/renderer-format-fields.json")}},directory);
#endif
    const std::array<D3DFORMAT,3> formats{
        static_cast<D3DFORMAT>(formatLayout.Read(formatBytes,0)),
        static_cast<D3DFORMAT>(formatLayout.Read(formatBytes,1)),
        static_cast<D3DFORMAT>(formatLayout.Read(formatBytes,2))};
    D3DDEVICE_CREATION_PARAMETERS creation{};
    RequireSuccess(device->GetCreationParameters(&creation));
    D3DDISPLAYMODE desktop{};
    RequireSuccess(direct->GetAdapterDisplayMode(creation.AdapterOrdinal,&desktop));
    const HRESULT compatible = direct->CheckDeviceType(creation.AdapterOrdinal,creation.DeviceType,desktop.Format,parameters.BackBufferFormat,FALSE);
    if (compatible == D3DERR_NOTAVAILABLE) { Require(modes.empty()); }
    else {
        RequireSuccess(compatible);
        std::vector<D3d9DisplayMode> expectedModes;
        const UINT count = direct->GetAdapterModeCount(creation.AdapterOrdinal,desktop.Format);
        for (UINT index = 0; index < count; ++index) {
            D3DDISPLAYMODE raw{};
            RequireSuccess(direct->EnumAdapterModes(creation.AdapterOrdinal,desktop.Format,index,&raw));
            const D3d9DisplayMode expected(static_cast<int>(raw.Width),static_cast<int>(raw.Height));
            Require(std::find(modes.begin(),modes.end(),expected) != modes.end());
            if (std::find(expectedModes.begin(),expectedModes.end(),expected) == expectedModes.end()) { expectedModes.push_back(expected); }
        }
        Require(expectedModes.size() == modes.size());
    }
    std::cout << "FULLSCREEN_MODES_CHECKED=" << modes.size() << '\n';
    for (int fullscreen : {0,1}) {
        for (int samples : {1,2,3,4,8,16}) {
            bool expectedSupport = true;
            for (D3DFORMAT format : formats) {
                DWORD quality = 0;
                const HRESULT supported = direct->CheckDeviceMultiSampleType(creation.AdapterOrdinal,creation.DeviceType,format,fullscreen == 0,
                    samples == 1 ? D3DMULTISAMPLE_NONE : static_cast<D3DMULTISAMPLE_TYPE>(samples),&quality);
                expectedSupport = expectedSupport && SUCCEEDED(supported) && quality > 0;
            }
            bool supported = true;
            try { binding.RequireMultisampleTarget(snapshot,samples,fullscreen,formats); } catch (const std::runtime_error&) { supported = false; }
            Require(supported == expectedSupport);
        }
    }
    for (int samples : {-1,0,17}) {
        bool rejected = false;
        try { binding.RequireMultisampleTarget(snapshot,samples,0,formats); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
    bool missingFormats = false;
    try { binding.RequireMultisampleTarget(snapshot,1,0,{}); } catch (const std::invalid_argument&) { missingFormats = true; }
    Require(missingFormats);
    bool foreignThread = false;
    std::thread other([&] {
        try { (void)binding.Capture(); } catch (const std::exception&) { foreignThread = true; }
    });
    other.join();
    Require(foreignThread);
    for (std::size_t offset : {0u,16u,36u}) {
        std::uint32_t original = 0;
        std::memcpy(&original,Object.data()+offset,sizeof(original));
        Write(offset,offset == 36 ? 1 : 0);
        bool rejected = false;
        try { (void)binding.Capture(); } catch (const std::runtime_error&) { rejected = true; }
        Require(rejected);
        Write(offset,original);
    }
    auto replacement = Object;
    Owner = replacement.data();
    bool replaced = false;
    try { binding.RequireIdentity(snapshot); } catch (const std::runtime_error&) { replaced = true; }
    Owner = Object.data();
    Require(replaced);
    const auto foreign = X86RendererBinding::Parse(Descriptor(),EngineThreadFixture::Binding());
    bool foreignSnapshot = false;
    try { foreign.RequireIdentity(snapshot); } catch (const std::invalid_argument&) { foreignSnapshot = true; }
    Require(foreignSnapshot);
#if defined(HELEN_TEST_RENDERER_VSYNC)
    const auto otherSnapshot = foreign.Capture();
    bool foreignPolicy = false;
    try { vsync.Publish(otherSnapshot,true); } catch (const std::invalid_argument&) { foreignPolicy = true; }
    Require(foreignPolicy && hooks.PresentationPolicy().GetVsyncOverride() == helen::D3d9VsyncOverride::ForceOff);
#endif
    // A successful reset proves the observer retained no swap-chain/default-pool COM reference.
    parameters.BackBufferWidth = 96;
    RequireSuccess(device->Reset(&parameters));
    refresh.VerifyDisplay(viewport,snapshot);
    binding.RequireIdentity(snapshot);
    Require(binding.Capture().Presentation.BackBufferWidth == 96 && snapshot.Presentation.BackBufferWidth == 64);
    Require(binding.CaptureForViewport(viewportBinding,viewport).Presentation.BackBufferWidth == 96);
    WriteViewport(76,96);
    Require(binding.CaptureForViewport(viewportBinding,viewportBinding.Capture()).Presentation.BackBufferWidth == 96);
#if defined(HELEN_TEST_RENDERER_VSYNC)
    hooks.Remove();
    bool noAuthority = false;
    try { vsync.RequireReady(snapshot); } catch (const std::runtime_error&) { noAuthority = true; }
    Require(noAuthority);
    std::cout << "X86_RENDERER_VSYNC_PASS\n";
#endif
#else
    (void)directory;
    bool rejected = false;
    try { (void)X86RendererBinding::Parse(Descriptor(),EngineThreadFixture::Binding()); } catch (const std::runtime_error&) { rejected = true; }
    Require(rejected);
#endif
}
}
#if defined(HELEN_TEST_BATMAN_GRAPHICS_WORKER)
/** @brief Exposes the immutable native return identity before CRT initialization; owns no dynamic state. */
extern "C" __declspec(dllexport) const void* __cdecl HelenGraphicsRefreshReturn() { return GraphicsRefreshReturn(); }
#pragma comment(linker,"/EXPORT:HelenGraphicsRefreshReturn=_HelenGraphicsRefreshReturn")
#endif
/** @brief Executes only owned native/driver fixtures; suppresses process crash dialogs. */
int main(int argc, char** argv) {
    SetErrorMode(0x8003);
    try { Require(argc == 2); Run(argv[1]); std::cout << "X86_RENDERER_BINDING_PASS\n"; return 0; }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
