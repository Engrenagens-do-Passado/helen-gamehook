#include "X86RenderingFlush.h"
#include "MainImageThreadBinding.h"
#include <windows.h>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <string>
#include <fstream>

namespace {
/** @brief Counts owned ABI entries to detect calls on rejected requests. */
int Calls = 0;
/** @brief Owned native slots model the engine's initialized flag and recorded thread ID. */
DWORD Initialized = 1;
/** @brief Populated with the actual test thread before constructing native adapters. */
DWORD EngineThread = 0;
/** @brief Simulates loss of engine lifetime during an entered rendering barrier. */
bool LoseInitialization = false;
/** @brief Keeps assertions active in optimized native fixtures. */
void Require(bool condition) {
    if (!condition) { throw std::runtime_error("Rendering flush assertion failed"); }
}
/** @brief No-argument cdecl callee mutates only owned test state. */
__declspec(noinline) void __cdecl FlushFixture() {
    ++Calls;
    if (LoseInitialization) { Initialized = 0; }
}
/** @brief Describes the compiled fixture through the production code parser. */
helen::script::MainImageCodeBinding Binding() {
    const std::uintptr_t address = reinterpret_cast<std::uintptr_t>(&FlushFixture);
    unsigned char bytes[8];
    std::memcpy(bytes, reinterpret_cast<const void*>(address), sizeof(bytes));
    std::string hex;
    for (unsigned char byte : bytes) { hex += "0123456789ABCDEF"[byte >> 4]; hex += "0123456789ABCDEF"[byte & 15]; }
    return helen::script::MainImageCodeBinding::Parse("{\"rva\":" +
        std::to_string(address - reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))) +
        ",\"expectedBytes\":\"" + hex + "\"}");
}
/** @brief Builds a descriptor for real main-image DWORD slots, never arbitrary worker-supplied memory. */
helen::script::MainImageThreadBinding ThreadBinding() {
    const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    return helen::script::MainImageThreadBinding::Parse("{\"initializedRva\":" +
        std::to_string(reinterpret_cast<std::uintptr_t>(&Initialized) - base) + ",\"threadIdRva\":" +
        std::to_string(reinterpret_cast<std::uintptr_t>(&EngineThread) - base) + "}");
}
/** @brief Tests actual native calls and rejection before unsafe entry. */
void Run() {
    using helen::script::X86RenderingFlush;
    EngineThread = GetCurrentThreadId();
    const auto thread = ThreadBinding();
    thread.Require();
    for (const std::string& invalid : {std::string("{}"), std::string("null"),
        std::string(R"({"initializedRva":4,"threadIdRva":4})"),
        std::string(R"({"initializedRva":3,"threadIdRva":8})"),
        std::string(R"({"initializedRva":0,"threadIdRva":8})")}) {
        bool rejected = false;
        try { (void)helen::script::MainImageThreadBinding::Parse(invalid); }
        catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
    EngineThread = 0;
    bool wrongRecordedThread = false;
    try { thread.Require(); } catch (const std::runtime_error&) { wrongRecordedThread = true; }
    EngineThread = GetCurrentThreadId();
    Require(wrongRecordedThread);
    bool foreignGateRejected = false;
    std::thread foreignGate([&] {
        try { thread.Require(); } catch (const std::runtime_error&) { foreignGateRejected = true; }
    });
    foreignGate.join();
    Require(foreignGateRejected);
    for (const std::uint32_t rva : {std::uint32_t{4294967292}, Binding().Rva & ~std::uint32_t{3}}) {
        const auto invalid = helen::script::MainImageThreadBinding::Parse("{\"initializedRva\":" +
            std::to_string(rva) + ",\"threadIdRva\":4}");
        bool rejected = false;
        try { invalid.Require(); } catch (const std::runtime_error&) { rejected = true; }
        Require(rejected);
    }
#if defined(_M_IX86)
    Initialized = 0;
    EngineThread = 0;
    X86RenderingFlush flush(Binding(), thread);
    Require(Calls == 0);
    bool earlyRejected = false;
    try { flush.Flush(); } catch (const std::runtime_error&) { earlyRejected = true; }
    Require(earlyRejected && Calls == 0);
    Initialized = 1;
    EngineThread = GetCurrentThreadId();
    flush.Flush();
    Require(Calls == 1);
    flush.Flush();
    Require(Calls == 2);
    Initialized = 0;
    bool uninitializedRejected = false;
    try { flush.Flush(); } catch (const std::runtime_error&) { uninitializedRejected = true; }
    X86RenderingFlush premature(Binding(), thread);
    Initialized = 1;
    Require(uninitializedRejected && Calls == 2);
    bool foreignRejected = false;
    std::thread foreign([&] {
        try { flush.Flush(); } catch (const std::logic_error&) { foreignRejected = true; }
    });
    foreign.join();
    Require(foreignRejected && Calls == 2);
    X86RenderingFlush invalid(helen::script::MainImageCodeBinding::Parse(R"({"rva":4294967295,"expectedBytes":"90"})"), thread);
    bool invalidRejected = false;
    try { invalid.Flush(); } catch (const std::runtime_error&) { invalidRejected = true; }
    Require(invalidRejected && Calls == 2);
    LoseInitialization = true;
    bool lostInitializationRejected = false;
    try { flush.Flush(); } catch (const std::runtime_error&) { lostInitializationRejected = true; }
    Require(lostInitializationRejected && Calls == 3 && Initialized == 0);
    LoseInitialization = false;
    Initialized = 1;
#else
    bool rejected = false;
    try { X86RenderingFlush flush(Binding(), thread); } catch (const std::runtime_error&) { rejected = true; }
    Require(rejected && Calls == 0);
#endif
}
/** @brief Parses an explicit bounded pack artifact without reading its game addresses in this foreign fixture process. */
void Candidate(const char* path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    Require(static_cast<bool>(file));
    const std::streamoff size = file.tellg();
    Require(size > 0 && size <= 4096);
    std::string bytes(static_cast<std::size_t>(size), '\0');
    file.seekg(0);
    Require(static_cast<bool>(file.read(bytes.data(), static_cast<std::streamsize>(size))));
    (void)helen::script::MainImageThreadBinding::Parse(bytes);
    std::cout << "ENGINE_THREAD_CANDIDATE_PARSE_PASS\n";
}
}
/** @brief Runs owned functions only, with process-local crash dialogs disabled. */
int main(int argc, char** argv) {
    SetErrorMode(0x8003);
    try {
        Require(argc == 1 || argc == 2);
        Run();
        if (argc == 2) { Candidate(argv[1]); }
        std::cout << "X86_RENDERING_FLUSH_PASS\n";
        return 0;
    }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
