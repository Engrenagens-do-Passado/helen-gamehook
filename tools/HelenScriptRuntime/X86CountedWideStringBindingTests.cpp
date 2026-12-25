#include "X86CountedWideStringBinding.h"
#include "CountedStringFixture.h"
#include <windows.h>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <thread>

namespace {
/** @brief Exact Unicode payload includes the final terminator in its counted length. */
wchar_t Text[4] = {L'A', L'\u03A9', L'B', 0};
/** @brief Fully owned fixture object; no live engine memory is touched. */
helen::script::tests::CountedStringFixture Object(Text, 4, 4);
/** @brief Main-image owner slot anchors the fixture via the actual native pointer binding. */
void* Slot = &Object;
/** @brief Fixture method address is compared but never invoked by the reader. */
__declspec(noinline) int Method() { return 17; }
/** @brief Read-only vtable required before the counted field can be used. */
int (*const Table[])() = {&Method};
/** @brief Retains assertions in optimized builds. */
void Require(bool condition) {
    if (!condition) { throw std::runtime_error("Counted string assertion failed"); }
}
/** @brief Declares the real owned x86 fixture header at offset four, independent of native layout helpers. */
std::string Descriptor() {
    return "{\"owner\":{\"rva\":" + std::to_string(reinterpret_cast<std::uintptr_t>(&Slot) -
        reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))) + "},\"dataOffset\":4,\"maximumCount\":8,\"vtable\":{\"rva\":" +
        std::to_string(reinterpret_cast<std::uintptr_t>(Table) - reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))) +
        ",\"entries\":[{\"offset\":0,\"rva\":" +
        std::to_string(reinterpret_cast<std::uintptr_t>(&Method) - reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))) + "}]}}";
}
/** @brief Proves exact counted-data behavior through the real native adapter. */
void Run() {
    using helen::script::X86CountedWideStringBinding;
#if defined(_M_IX86)
    Object.Prefix = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Table));
    const auto binding = X86CountedWideStringBinding::Parse(Descriptor());
    Require(binding.Capture() == L"A\u03A9B");
    for (int mode : {0, 1, 2, 3, 4, 5, 6, 7, 8, 9}) {
        Object.Data = Text; Object.Count = 4; Object.Capacity = 4; Text[1] = L'\u03A9'; Text[3] = 0;
        if (mode == 0) { Object.Data = nullptr; }
        else if (mode == 1) { Object.Count = 1; }
        else if (mode == 2) { Object.Count = 9; Object.Capacity = 9; }
        else if (mode == 3) { Object.Capacity = 3; }
        else if (mode == 4) { Text[1] = 0; }
        else if (mode == 5) { Text[3] = L'x'; }
        else if (mode == 6) { Object.Count = -1; }
        else if (mode == 7) { Object.Capacity = -1; }
        else if (mode == 8) { Object.Data = reinterpret_cast<wchar_t*>(1); }
        else { Object.Prefix = 0; }
        bool rejected = false;
        try { (void)binding.Capture(); } catch (const std::runtime_error&) { rejected = true; }
        Require(rejected);
    }
    Object.Data = Text; Object.Count = 4; Object.Capacity = 4; Text[1] = L'\u03A9'; Text[3] = 0;
    Object.Prefix = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Table));
    bool foreignRejected = false;
    std::thread foreign([&] {
        try { (void)binding.Capture(); } catch (const std::logic_error&) { foreignRejected = true; }
    });
    foreign.join();
    Require(foreignRejected && binding.Capture() == L"A\u03A9B");
    for (unsigned offset : {0U, 5U, 4100U}) {
        std::string invalid = Descriptor();
        invalid.replace(invalid.find("\"dataOffset\":4"), 14, "\"dataOffset\":" + std::to_string(offset));
        bool rejected = false;
        try { (void)X86CountedWideStringBinding::Parse(invalid); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
    for (const char* invalid : {"{}", R"({"owner":{"rva":1},"dataOffset":0,"maximumCount":8})",
        R"({"owner":{"rva":1},"dataOffset":5,"maximumCount":8})",
        R"({"owner":{"rva":1},"dataOffset":4100,"maximumCount":8})",
        R"({"owner":{"rva":1},"dataOffset":4,"maximumCount":1})",
        R"({"owner":{"rva":1},"dataOffset":4,"maximumCount":32769})",
        R"({"owner":{"rva":1},"dataOffset":4,"maximumCount":8,"fallback":"root"})"}) {
        bool rejected = false;
        try { (void)X86CountedWideStringBinding::Parse(invalid); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
    for (const char* invalid : {"{}", R"({"owner":{"rva":1},"dataOffset":0,"maximumCount":8})",
        R"({"owner":{"rva":1},"dataOffset":5,"maximumCount":8})",
        R"({"owner":{"rva":1},"dataOffset":4100,"maximumCount":8})",
        R"({"owner":{"rva":1},"dataOffset":4,"maximumCount":1})",
        R"({"owner":{"rva":1},"dataOffset":4,"maximumCount":32769})",
        R"({"owner":{"rva":1},"dataOffset":4,"maximumCount":8,"fallback":"root"})"}) {
        bool rejected = false;
        try { (void)X86CountedWideStringBinding::Parse(invalid); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
#else
    bool rejected = false;
    try { (void)X86CountedWideStringBinding::Parse(Descriptor()); } catch (const std::runtime_error&) { rejected = true; }
    Require(rejected);
#endif
}
/** @brief Parses the actual bounded pack artifact without capturing any of its foreign process addresses. */
void Candidate(const char* path) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    Require(static_cast<bool>(input));
    const std::streamoff size = input.tellg();
    Require(size > 0 && size <= 4096);
    std::string json(static_cast<std::size_t>(size), '\0');
    input.seekg(0);
    Require(static_cast<bool>(input.read(json.data(), static_cast<std::streamsize>(size))));
    const auto binding = helen::script::X86CountedWideStringBinding::Parse(json);
    (void)binding;
    std::cout << "COUNTED_STRING_CANDIDATE_PARSE_PASS\n";
}
}
/** @brief Runs bounded owned memory tests with crash dialogs suppressed locally. */
int main(int argc, char** argv) {
    SetErrorMode(0x8003);
    try {
        Require(argc == 1 || argc == 2);
        Run();
        if (argc == 2) { Candidate(argv[1]); }
        std::cout << "X86_COUNTED_WIDE_STRING_BINDING_PASS\n";
        return 0;
    }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
