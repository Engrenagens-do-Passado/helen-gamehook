#include "X86ViewportBinding.h"
#include "X86ViewportResize.h"
#include "EngineThreadFixture.h"
#include <windows.h>
#include <algorithm>
#include <array>
#include <cstring>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <thread>

namespace {
/** @brief Native test method is only identity evidence and must never be invoked. */
__declspec(noinline) int Method() { throw std::runtime_error("Viewport capture invoked engine code"); }
/** @brief Immutable fixture type evidence with one selected method. */
int (*const Table[])() = {&Method};
/** @brief Owned fixture object uses the actual pack's approved byte extent. */
std::array<std::byte,132> Object{};
/** @brief Single viewport element stored independently of its main-image array slot. */
void* Element = Object.data();
/** @brief Main-image array storage declaration consumed by the production resolver. */
void* Data = &Element;
/** @brief Exactly one fixture viewport is present. */
std::int32_t Count = 1;
/** @brief Counts actual fixed-ABI resize calls in owned fixture memory. */
unsigned ResizeCalls = 0;
/** @brief Simulates engine authority loss after a resize has already changed owned state. */
bool LoseResizeThread = false;
/** @brief Release assertions remain active for native fixtures. */
void Require(bool value) { if (!value) { throw std::runtime_error("Viewport observation assertion failed"); } }
/** @brief Reads one bounded explicit pack descriptor without discovery or game access. */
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
/** @brief Writes only owned fixture bytes at independently known legacy offsets. */
void Write(std::size_t offset, std::uint32_t value) { std::memcpy(Object.data()+offset,&value,sizeof(value)); }
/** @brief ABI-compatible resize callee checks ECX/placement arguments and changes only owned display fields. */
__declspec(noinline) void __fastcall ResizeFixture(void* owner, void*, unsigned width, unsigned height, int fullscreen, int x, int y) {
    Require(owner == Object.data() && x == -1 && y == -1 && (fullscreen == 0 || fullscreen == 1));
    ++ResizeCalls;
    Write(76,width); Write(80,height); Write(88,4u | static_cast<unsigned>(fullscreen));
    if (LoseResizeThread) { helen::script::EngineThreadFixture::Initialized = 0; }
}
/** @brief Declares exact compiled resize fixture bytes as a native-only code binding. */
helen::script::MainImageCodeBinding ResizeEntry() {
    const auto address = reinterpret_cast<std::uintptr_t>(&ResizeFixture);
    const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    std::array<unsigned char,16> bytes{};
    std::memcpy(bytes.data(),reinterpret_cast<const void*>(address),bytes.size());
    std::string hex;
    for (unsigned char value : bytes) { hex += "0123456789abcdef"[value >> 4]; hex += "0123456789abcdef"[value & 15]; }
    return helen::script::MainImageCodeBinding::Parse("{\"rva\":"+std::to_string(address-base)+",\"expectedBytes\":\""+hex+"\"}");
}
/** @brief Destroys the hidden fixture window on its creating thread and checks cleanup. */
void Destroy(HWND window) { if (window && !DestroyWindow(window)) { std::terminate(); } }
/** @brief Produces one explicit malformed role document without modifying the actual pack descriptor. */
std::string Replace(std::string text, std::string_view before, std::string_view after) {
    const auto position = text.find(before);
    Require(position != std::string::npos);
    text.replace(position,before.size(),after);
    return text;
}
/** @brief Exercises the complete owner/type/window/idle/dimension observation against actual pack field data. */
void Run(const std::string& directory) {
    using namespace helen::script;
    const auto layout = Int32PayloadLayout::Parse(Read(directory+"/viewport-fields.json"));
    const auto roles = Read(directory+"/viewport-observation.json");
    const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    const std::string type = "{\"rva\":"+std::to_string(reinterpret_cast<std::uintptr_t>(Table)-base)+
        ",\"entries\":[{\"offset\":0,\"rva\":"+std::to_string(reinterpret_cast<std::uintptr_t>(&Method)-base)+"}]}";
#if defined(_M_IX86)
    EngineThreadFixture::ThreadId = GetCurrentThreadId();
    EngineThreadFixture::Initialized = 0;
    const X86WindowObjectBinding windowBinding(
        X86SingleObjectBinding::Parse("{\"dataRva\":"+std::to_string(reinterpret_cast<std::uintptr_t>(&Data)-base)+
            ",\"countRva\":"+std::to_string(reinterpret_cast<std::uintptr_t>(&Count)-base)+"}",EngineThreadFixture::Binding()),
        X86VtableBinding::Parse(type),layout,3);
    const auto binding = X86ViewportBinding::Parse(windowBinding,X86VtableBinding::Parse(type),roles);
    for (const std::string& invalid : {
        std::string("{}"), std::string(4097,' '),
        Replace(roles,"\"widthField\": 0","\"widthField\": 64"),
        Replace(roles,"\"widthField\": 0","\"widthField\": 6"),
        Replace(roles,"\"widthField\": 0","\"widthField\": 1"),
        Replace(roles,"\"widthField\": 0","\"widthField\": 0.5"),
        Replace(roles,"\"fullscreenMask\": 1","\"fullscreenMask\": 3"),
        Replace(roles,"\"fullscreenMask\": 1","\"fullscreenMask\": 0"),
        Replace(roles,"\"secondaryOffset\": 4","\"secondaryOffset\": 3"),
        Replace(roles,"\"secondaryOffset\": 4","\"secondaryOffset\": 132")}) {
        bool invalidRoles = false;
        try { (void)X86ViewportBinding::Parse(windowBinding,X86VtableBinding::Parse(type),invalid); }
        catch (const std::invalid_argument&) { invalidRoles = true; }
        Require(invalidRoles);
    }
    bool uninitialized = false;
    try { (void)binding.Capture(); } catch (const std::exception&) { uninitialized = true; }
    Require(uninitialized);
    EngineThreadFixture::Initialized = 1;
    std::unique_ptr<std::remove_pointer_t<HWND>,decltype(&Destroy)> window(
        CreateWindowExW(0,L"STATIC",L"HelenHook viewport fixture",WS_POPUP,0,0,64,64,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr),Destroy);
    Require(window.get() != nullptr && !IsWindowVisible(window.get()));
    Write(0,static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Table)));
    Write(4,static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Table)));
    Write(76,1920); Write(80,1080); Write(88,4);
    Write(96,static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(window.get())));
    const auto before = binding.Capture();
    Require(before.Width == 1920 && before.Height == 1080 && !before.Fullscreen && before.Object.Window.Window == window.get());
    binding.RequireSameDisplay(before);
    const auto foreign = X86ViewportBinding::Parse(windowBinding,X86VtableBinding::Parse(type),roles);
    bool foreignSnapshot = false;
    try { foreign.RequireSameDisplay(before); } catch (const std::invalid_argument&) { foreignSnapshot = true; }
    Require(foreignSnapshot);
    for (std::size_t offset : {76u,80u}) {
        std::uint32_t original = 0;
        std::memcpy(&original,Object.data()+offset,sizeof(original));
        Write(offset,original+100);
        bool changedSize = false;
        try { binding.RequireSameDisplay(before); } catch (const std::runtime_error&) { changedSize = true; }
        Require(changedSize);
        Write(offset,original);
    }
    Write(88,5);
    Require(binding.Capture().Fullscreen);
    bool changed = false;
    try { binding.RequireSameDisplay(before); } catch (const std::runtime_error&) { changed = true; }
    Require(changed);
    Write(88,4);
    for (std::size_t offset : {76u,80u,100u,128u,4u}) {
        std::uint32_t original = 0;
        std::memcpy(&original,Object.data()+offset,sizeof(original));
        Write(offset,offset == 100 || offset == 128 ? 1u : 0u);
        bool rejected = false;
        try { (void)binding.Capture(); } catch (const std::runtime_error&) { rejected = true; }
        Require(rejected);
        Write(offset,original);
    }
    Write(76,0xffffffff);
    bool negative = false;
    try { (void)binding.Capture(); } catch (const std::runtime_error&) { negative = true; }
    Require(negative);
    Write(76,1920);
    std::array<std::byte,132> replacement = Object;
    Element = replacement.data();
    bool replaced = false;
    try { binding.RequireSameDisplay(before); } catch (const std::runtime_error&) { replaced = true; }
    Element = Object.data();
    Require(replaced);
    binding.RequireSameDisplay(before);
    Require(std::equal(Object.begin(),Object.end(),before.Object.Bytes.begin(),before.Object.Bytes.end()));
    const X86ViewportResize resize(binding,ResizeEntry(),EngineThreadFixture::Binding());
    resize.RequireReady(before,2560,1440,1);
    Require(ResizeCalls == 0 && binding.Capture().Width == 1920);
    bool noOp = false;
    try { resize.RequireReady(before,1920,1080,0); } catch (const std::invalid_argument&) { noOp = true; }
    Require(noOp && ResizeCalls == 0);
    for (int invalid : {-1,0}) {
        bool invalidSize = false;
        try { resize.Invoke(before,invalid,1440,1); } catch (const std::invalid_argument&) { invalidSize = true; }
        Require(invalidSize && ResizeCalls == 0);
    }
    bool invalidMode = false;
    try { resize.Invoke(before,2560,1440,2); } catch (const std::invalid_argument&) { invalidMode = true; }
    Require(invalidMode && ResizeCalls == 0);
    const X86ViewportResize invalidEntry(binding,MainImageCodeBinding::Parse(R"({"rva":4294967295,"expectedBytes":"00"})"),EngineThreadFixture::Binding());
    bool invalidCode = false;
    try { invalidEntry.Invoke(before,2560,1440,1); } catch (const std::runtime_error&) { invalidCode = true; }
    Require(invalidCode && ResizeCalls == 0);
    bool wrongThread = false;
    std::thread other([&] {
        try { resize.Invoke(before,2560,1440,1); } catch (const std::exception&) { wrongThread = true; }
    });
    other.join();
    Require(wrongThread && ResizeCalls == 0);
    resize.Invoke(before,2560,1440,1);
    Require(ResizeCalls == 1);
    resize.VerifyTarget(before,2560,1440,1);
    Require(before.Width == 1920 && binding.Capture().Width == 2560 && binding.Capture().Height == 1440 && binding.Capture().Fullscreen);
    bool staleResize = false;
    try { resize.Invoke(before,1280,720,0); } catch (const std::runtime_error&) { staleResize = true; }
    Require(staleResize && ResizeCalls == 1);
    bool wrongReadback = false;
    try { resize.VerifyTarget(before,1280,720,0); } catch (const std::runtime_error&) { wrongReadback = true; }
    Require(wrongReadback && ResizeCalls == 1);
    const auto resized = binding.Capture();
    LoseResizeThread = true;
    bool lostAuthority = false;
    try { resize.Invoke(resized,1920,1080,0); } catch (const std::runtime_error&) { lostAuthority = true; }
    LoseResizeThread = false;
    EngineThreadFixture::Initialized = 1;
    Require(lostAuthority && ResizeCalls == 2);
    resize.VerifyTarget(resized,1920,1080,0);
#else
    (void)layout; (void)roles;
    bool rejected = false;
    try { (void)X86VtableBinding::Parse(type); } catch (const std::runtime_error&) { rejected = true; }
    Require(rejected);
#endif
}
}
/** @brief Exercises only owned process data and a hidden window; crash dialogs are disabled. */
int main(int argc, char** argv) {
    SetErrorMode(0x8003);
    try { Require(argc == 2); Run(argv[1]); std::cout << "X86_VIEWPORT_BINDING_PASS\n"; return 0; }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
