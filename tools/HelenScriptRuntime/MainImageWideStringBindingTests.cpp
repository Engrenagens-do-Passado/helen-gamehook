#include "MainImageWideStringBinding.h"
#include <windows.h>
#include <iostream>
#include <stdexcept>
#include <thread>

#pragma section(".hhwcode", read, execute)
/** @brief Matching UTF-16 bytes in executable storage must not gain filename authority. */
__declspec(allocate(".hhwcode")) const wchar_t CodeBuffer[2] = {L'a', 0};

namespace {
/** @brief Owned writable main-image buffer uses non-ASCII characters to catch lossy conversion. */
wchar_t Buffer[32] = L"C:\\fixture\\\u03A9.ini";
/** @brief Nonterminated buffer must never cause an unbounded string read. */
const wchar_t Unterminated[2] = {L'a', L'b'};
/** @brief Empty state cannot be repaired by a default filename. */
const wchar_t Empty[2] = {0, 0};
/** @brief A terminator at the final allowed code unit is valid. */
const wchar_t LastTerminator[2] = {L'a', 0};
/** @brief Keeps fixture assertions active in optimized builds. */
void Require(bool condition) {
    if (!condition) { throw std::runtime_error("Wide string binding assertion failed"); }
}
/** @brief Describes an actual fixture buffer using its loaded image-relative address. */
std::string Descriptor(const void* address, unsigned capacity) {
    return "{\"rva\":" + std::to_string(reinterpret_cast<std::uintptr_t>(address) -
        reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))) + ",\"capacity\":" + std::to_string(capacity) + "}";
}
/** @brief Proves bounded native capture, thread affinity and strict invalid-data handling. */
void Run() {
    using helen::script::MainImageWideStringBinding;
    const auto binding = MainImageWideStringBinding::Parse(Descriptor(Buffer, 32));
    Require(binding.Capture() == L"C:\\fixture\\\u03A9.ini");
    Buffer[0] = L'D';
    Require(binding.Capture() == L"D:\\fixture\\\u03A9.ini");
    Buffer[0] = L'C';
    Require(MainImageWideStringBinding::Parse(Descriptor(LastTerminator, 2)).Capture() == L"a");
    bool foreignRejected = false;
    std::thread foreign([&] {
        try { (void)binding.Capture(); } catch (const std::logic_error&) { foreignRejected = true; }
    });
    foreign.join();
    Require(foreignRejected);
    for (const std::string& json : {Descriptor(Empty, 2), Descriptor(Unterminated, 2), Descriptor(CodeBuffer, 2),
        std::string(R"({"rva":4294967295,"capacity":2})")}) {
        bool rejected = false;
        try { (void)MainImageWideStringBinding::Parse(json).Capture(); }
        catch (const std::runtime_error&) { rejected = true; }
        Require(rejected);
    }
    for (const char* json : {"{}", R"({"rva":0,"capacity":2})", R"({"rva":1,"capacity":1})",
        R"({"rva":1,"capacity":32769})", R"({"rva":1,"capacity":2.5})",
        R"({"rva":1,"capacity":2,"fallback":"default.ini"})"}) {
        bool rejected = false;
        try { (void)MainImageWideStringBinding::Parse(json); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
}
}
/** @brief Runs only owned memory fixtures with process-local crash-dialog suppression. */
int main() {
    SetErrorMode(0x8003);
    try { Run(); std::cout << "MAIN_IMAGE_WIDE_STRING_BINDING_PASS\n"; return 0; }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
