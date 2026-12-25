#include "MainImageCodeBinding.h"
#include <windows.h>
#include <array>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

#pragma section(".hhcode", read, execute)
/** @brief Literal image-backed executable bytes used only as a resolver fixture, never invoked. */
__declspec(allocate(".hhcode")) const unsigned char ExecutableFixture[]{0x90, 0xC3, 0xCC, 0x90, 0xC3, 0xCC, 0x90, 0xCC};
/** @brief Identical readable data must not acquire executable authority merely because its bytes match. */
const unsigned char DataFixture[]{0x90, 0xC3, 0xCC, 0x90, 0xC3, 0xCC, 0x90, 0xCC};

namespace {
/** @brief Retains native assertions in optimized fixture builds. */
void Require(bool condition, const char* message) {
    if (!condition) { throw std::runtime_error(message); }
}
/** @brief Creates a descriptor from the fixture's actual image-relative location and independent literal bytes. */
std::string Descriptor(const void* address) {
    const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    return "{\"rva\":" + std::to_string(reinterpret_cast<std::uintptr_t>(address) - base) + ",\"expectedBytes\":\"90C3CC90C3CC90CC\"}";
}
/** @brief Temporarily changes only the fixture executable's dedicated section, proving writable code is refused and restoring protection. */
void RejectWritableCode(const helen::script::MainImageCodeBinding& binding) {
    DWORD previous = 0;
    void* const address = const_cast<unsigned char*>(ExecutableFixture);
    Require(VirtualProtect(address, sizeof(ExecutableFixture), PAGE_EXECUTE_READWRITE, &previous) != FALSE,
        "Cannot prepare owned writable-code fixture");
    bool rejected = false;
    try { (void)binding.Resolve(); } catch (const std::exception&) { rejected = true; }
    DWORD discarded = 0;
    Require(VirtualProtect(address, sizeof(ExecutableFixture), previous, &discarded) != FALSE,
        "Cannot restore owned code fixture protection");
    Require(rejected, "Writable executable bytes acquired read-only code authority");
    Require(binding.Resolve() == reinterpret_cast<std::uintptr_t>(ExecutableFixture), "Restored code fixture no longer resolves");
}
/** @brief Checks real loaded-image resolution while refusing non-code and altered/out-of-image byte contracts. */
void Run() {
    using helen::script::MainImageCodeBinding;
    const auto binding = MainImageCodeBinding::Parse(Descriptor(ExecutableFixture));
    Require(binding.Resolve() == reinterpret_cast<std::uintptr_t>(ExecutableFixture), "Code binding resolved the wrong loaded address");
    RejectWritableCode(binding);
    std::string changed = Descriptor(ExecutableFixture);
    changed.replace(changed.find("90C3"), 4, "00C3");
    for (const std::string& json : {Descriptor(DataFixture),
        std::string("{\"rva\":4294967295,\"expectedBytes\":\"90\"}"),
        changed}) {
        bool rejected = false;
        try { (void)MainImageCodeBinding::Parse(json).Resolve(); } catch (const std::exception&) { rejected = true; }
        Require(rejected, "Non-code, out-of-image or changed-byte binding was resolved");
    }
    for (const char* json : {"{}", R"({"rva":0,"expectedBytes":"90"})", R"({"rva":-1,"expectedBytes":"90"})",
        R"({"rva":1.5,"expectedBytes":"90"})", R"({"rva":4294967296,"expectedBytes":"90"})",
        R"({"rva":1,"expectedBytes":""})", R"({"rva":1,"expectedBytes":"9"})",
        R"({"rva":1,"expectedBytes":"??"})", R"({"rva":1,"expectedBytes":"90 90"})",
        R"({"rva":1,"expectedBytes":"GG"})", R"({"rva":1,"expectedBytes":"90","module":"other.dll"})"}) {
        bool rejected = false;
        try { (void)MainImageCodeBinding::Parse(json); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected, "Malformed code descriptor was admitted");
    }
    bool oversized = false;
    try { (void)MainImageCodeBinding::Parse("{\"rva\":1,\"expectedBytes\":\"" + std::string(130, '9') + "\"}"); }
    catch (const std::invalid_argument&) { oversized = true; }
    Require(oversized, "Unbounded expected-byte descriptor was admitted");
}
/** @brief Parses an explicit descriptor artifact without resolving it in this unrelated fixture executable. */
void ParseCandidate(const char* path) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input) { throw std::runtime_error("Candidate descriptor cannot be opened"); }
    const std::streamoff size = input.tellg();
    Require(size > 0 && size <= 4096, "Candidate descriptor exceeds parser bounds");
    std::string json(static_cast<std::size_t>(size), '\0');
    input.seekg(0);
    Require(static_cast<bool>(input.read(json.data(), static_cast<std::streamsize>(size))), "Candidate descriptor read was incomplete");
    const auto binding = helen::script::MainImageCodeBinding::Parse(json);
    std::cout << "MAIN_IMAGE_CODE_CANDIDATE_PASS " << binding.Rva << '\n';
}
}
/** @brief Reports resolver outcomes without invoking fixture bytes or touching installed files. */
int main(int argc, char** argv) {
    SetErrorMode(0x8003);
    try {
        Require(argc == 1 || argc == 2, "Supply at most one descriptor artifact");
        Run();
        if (argc == 2) { ParseCandidate(argv[1]); }
        std::cout << "MAIN_IMAGE_CODE_BINDING_PASS\n"; return 0;
    }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
