#include "X86MainImagePointerBinding.h"
#include <windows.h>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>

namespace {
/** @brief Writable main-image pointer slot; only this fixture's owner thread changes it. */
void* Slot = nullptr;
/** @brief Preserves fixture assertions under Release optimization. */
void Require(bool condition) {
    if (!condition) { throw std::runtime_error("Pointer binding assertion failed"); }
}
/** @brief Declares the actual owned fixture slot without copying its current pointer value into the contract. */
std::string Descriptor() {
    const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    return "{\"rva\":" + std::to_string(reinterpret_cast<std::uintptr_t>(&Slot) - base) + "}";
}
/** @brief Exercises real image/heap memory and rejects replacement, missing state and foreign-thread access. */
void Run() {
    using helen::script::X86MainImagePointerBinding;
#if defined(_M_IX86)
    const auto binding = X86MainImagePointerBinding::Parse(Descriptor());
    bool nullRejected = false;
    try { (void)binding.Capture(); } catch (const std::runtime_error&) { nullRejected = true; }
    Require(nullRejected);
    const auto first = std::make_unique<int>(17);
    const auto second = std::make_unique<int>(23);
    Slot = first.get();
    Require(binding.Capture() == first.get());
    binding.RequireSame(first.get());
    Slot = second.get();
    bool replaced = false;
    try { binding.RequireSame(first.get()); } catch (const std::runtime_error&) { replaced = true; }
    Require(replaced && binding.Capture() == second.get());
    bool wrongThread = false;
    std::thread foreign([&] {
        try { (void)binding.Capture(); } catch (const std::logic_error&) { wrongThread = true; }
    });
    foreign.join();
    Require(wrongThread);
    Slot = reinterpret_cast<void*>(1);
    bool unreadable = false;
    try { (void)binding.Capture(); } catch (const std::runtime_error&) { unreadable = true; }
    Require(unreadable);
    Slot = first.get();
    bool badRva = false;
    try { (void)X86MainImagePointerBinding::Parse(R"({"rva":4294967295})").Capture(); }
    catch (const std::runtime_error&) { badRva = true; }
    Require(badRva);
    for (const char* json : {"{}", R"({"rva":0})", R"({"rva":-1})", R"({"rva":1.5})",
        R"({"rva":4294967296})", R"({"rva":1,"address":1})"}) {
        bool rejected = false;
        try { (void)X86MainImagePointerBinding::Parse(json); }
        catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
    Slot = nullptr;
#else
    bool rejected = false;
    try { (void)X86MainImagePointerBinding::Parse(Descriptor()); }
    catch (const std::runtime_error&) { rejected = true; }
    Require(rejected);
#endif
}
}
/** @brief Runs only owned memory fixtures and suppresses crash dialogs locally. */
int main() {
    SetErrorMode(0x8003);
    try { Run(); std::cout << "X86_MAIN_IMAGE_POINTER_BINDING_PASS\n"; return 0; }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
