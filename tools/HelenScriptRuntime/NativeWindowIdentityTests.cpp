#include "NativeWindowIdentity.h"
#include "X86WindowObjectBinding.h"
#include "EngineThreadFixture.h"
#include <array>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <thread>
#include <type_traits>

namespace {
/** @brief Stable fixture method evidence is never invoked during capture. */
__declspec(noinline) int ObjectMethod() { return 17; }
/** @brief Read-only native type evidence for the owned object. */
int (*const ObjectTable[])() = {&ObjectMethod};
/** @brief Fixture object holds a vtable, window bit pattern and an unrelated scalar. */
std::array<std::uintptr_t,3> Object{};
/** @brief Equal-content replacement still has distinct native ownership. */
std::array<std::uintptr_t,3> Replacement{};
/** @brief Single element indirection mirrors the production array-owner resolver. */
void* Element = Object.data();
/** @brief Main-image array pointer slot. */
void* Data = &Element;
/** @brief Main-image cardinality required by the resolver. */
std::int32_t Count = 1;
/** @brief Keeps owned-window assertions active in Release builds. */
void Require(bool condition) { if (!condition) { throw std::runtime_error("Native window identity fixture failed"); } }
/** @brief Destroys only this fixture's hidden window on its creator thread, treating cleanup failure as fatal. */
void DestroyFixtureWindow(HWND window) { if (window && !DestroyWindow(window)) { std::terminate(); } }
/** @brief Builds the production composition from owned native declarations, without inspecting window state. */
helen::script::X86WindowObjectBinding Binding(std::uint32_t windowField = 0) {
    using namespace helen::script;
    const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    return X86WindowObjectBinding(
        X86SingleObjectBinding::Parse("{\"dataRva\":" + std::to_string(reinterpret_cast<std::uintptr_t>(&Data)-base) +
            ",\"countRva\":" + std::to_string(reinterpret_cast<std::uintptr_t>(&Count)-base) + "}",EngineThreadFixture::Binding()),
        X86VtableBinding::Parse("{\"rva\":" + std::to_string(reinterpret_cast<std::uintptr_t>(ObjectTable)-base) +
            ",\"entries\":[{\"offset\":0,\"rva\":" + std::to_string(reinterpret_cast<std::uintptr_t>(&ObjectMethod)-base) + "}]}"),
        Int32PayloadLayout::Parse(R"({"byteSize":12,"fields":[{"id":0,"offset":4,"writable":false},{"id":1,"offset":8,"writable":false}]})"),windowField);
}
/** @brief Checks typed object/window composition and owner-preserving identity after legitimate scalar changes. */
void ObjectCapture(HWND window) {
#if defined(_M_IX86)
    helen::script::EngineThreadFixture::ThreadId = GetCurrentThreadId();
    for (std::uint32_t invalidField : {2u,63u,64u}) {
        bool rejected = false;
        try { (void)Binding(invalidField); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
    Object = {reinterpret_cast<std::uintptr_t>(ObjectTable),reinterpret_cast<std::uintptr_t>(window),17};
    const auto binding = Binding();
    const auto snapshot = binding.Capture();
    Require(snapshot.Window.Window == window && binding.Layout.Read(snapshot.Bytes,1) == 17);
    Object[2] = 23;
    binding.RequireIdentity(snapshot);
    Require(binding.Layout.Read(snapshot.Bytes,1) == 17 && binding.Layout.Read(binding.Capture().Bytes,1) == 23);
    const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    const auto secondary = helen::script::X86VtableBinding::Parse("{\"rva\":" + std::to_string(reinterpret_cast<std::uintptr_t>(ObjectTable)-base) +
        ",\"entries\":[{\"offset\":0,\"rva\":" + std::to_string(reinterpret_cast<std::uintptr_t>(&ObjectMethod)-base) + "}]}");
    Object[2] = reinterpret_cast<std::uintptr_t>(ObjectTable);
    const auto typedSnapshot = binding.Capture();
    binding.RequireSubobject(typedSnapshot,secondary,8);
    for (std::size_t offset : {1u,9u,12u,65536u}) {
        bool invalidOffset = false;
        try { binding.RequireSubobject(typedSnapshot,secondary,offset); } catch (const std::invalid_argument&) { invalidOffset = true; }
        Require(invalidOffset);
    }
    Object[2] = 23;
    bool changedSecondary = false;
    try { binding.RequireSubobject(typedSnapshot,secondary,8); } catch (const std::runtime_error&) { changedSecondary = true; }
    Require(changedSecondary);
    Object[2] = reinterpret_cast<std::uintptr_t>(ObjectTable);
    bool wrongBaseline = false;
    try { binding.RequireSubobject(snapshot,secondary,8); } catch (const std::runtime_error&) { wrongBaseline = true; }
    Require(wrongBaseline);
    Replacement = Object;
    Element = Replacement.data();
    bool replaced = false;
    try { binding.RequireIdentity(snapshot); } catch (const std::runtime_error&) { replaced = true; }
    bool replacedSubobject = false;
    try { binding.RequireSubobject(typedSnapshot,secondary,8); } catch (const std::runtime_error&) { replacedSubobject = true; }
    Element = Object.data();
    Require(replaced && replacedSubobject);
    const auto foreign = Binding();
    bool foreignSnapshot = false;
    try { foreign.RequireIdentity(snapshot); } catch (const std::invalid_argument&) { foreignSnapshot = true; }
    Require(foreignSnapshot);
    bool foreignSubobject = false;
    try { foreign.RequireSubobject(typedSnapshot,secondary,8); } catch (const std::invalid_argument&) { foreignSubobject = true; }
    Require(foreignSubobject);
    Object[0] = 0;
    bool wrongType = false;
    try { (void)binding.Capture(); } catch (const std::runtime_error&) { wrongType = true; }
    Object[0] = reinterpret_cast<std::uintptr_t>(ObjectTable);
    Require(wrongType);
    Object[1] = 0;
    bool missingWindow = false;
    try { (void)binding.Capture(); } catch (const std::invalid_argument&) { missingWindow = true; }
    Object[1] = reinterpret_cast<std::uintptr_t>(window);
    Require(missingWindow);
#else
    (void)window;
    bool rejected = false;
    try { (void)Binding(); } catch (const std::runtime_error&) { rejected = true; }
    Require(rejected);
#endif
}
/** @brief Tests explicit window ownership without enumeration, display changes, or visible test UI. */
void Run() {
    using helen::script::NativeWindowIdentity;
    std::unique_ptr<std::remove_pointer_t<HWND>,decltype(&DestroyFixtureWindow)> window(
        CreateWindowExW(0,L"STATIC",L"HelenHook native identity fixture",WS_POPUP,0,0,64,64,
            nullptr,nullptr,GetModuleHandleW(nullptr),nullptr),DestroyFixtureWindow);
    Require(window.get() && !IsWindowVisible(window.get()));
    const auto identity = NativeWindowIdentity::Capture(window.get());
    Require(identity.Window == window.get());
    identity.RequireCurrent();
    ObjectCapture(window.get());
    bool foreignCapture = false;
    bool foreignUse = false;
    std::thread foreign([&] {
        try { (void)NativeWindowIdentity::Capture(window.get()); } catch (const std::runtime_error&) { foreignCapture = true; }
        try { identity.RequireCurrent(); } catch (const std::logic_error&) { foreignUse = true; }
    });
    foreign.join();
    Require(foreignCapture && foreignUse);
    window.reset();
    bool destroyed = false;
    try { identity.RequireCurrent(); } catch (const std::runtime_error&) { destroyed = true; }
    Require(destroyed);
    bool missing = false;
    try { (void)NativeWindowIdentity::Capture(nullptr); } catch (const std::invalid_argument&) { missing = true; }
    Require(missing);
}
}
/** @brief Creates only a hidden owned fixture window and suppresses crash dialogs for this process. */
int main() {
    SetErrorMode(0x8003);
    try { Run(); std::cout << "NATIVE_WINDOW_IDENTITY_PASS\n"; return 0; }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
