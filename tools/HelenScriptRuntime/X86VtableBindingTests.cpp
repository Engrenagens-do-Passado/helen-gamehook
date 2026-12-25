#include "X86VtableBinding.h"
#include <windows.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <array>
#include <cstring>
#include <memory>
#include <fstream>

namespace {
/** @brief Distinct compiled method address used for read-only pointer comparison, never invoked. */
__declspec(noinline) int First() { return 1; }
/** @brief Different method address detects mismatched expected targets, never invoked. */
__declspec(noinline) int Second() { return 2; }
/** @brief Literal read-only table with the two compiled method relocations. */
int (*const Table[])() = {&First, &Second};
/** @brief Writable table must not acquire immutable vtable authority even with matching entries. */
int (*WritableTable[])() = {&First, &Second};
/** @brief Retains test assertions under Release optimization. */
void Require(bool condition) {
    if (!condition) { throw std::runtime_error("Vtable assertion failed"); }
}
/** @brief Releases only the fixture's reserved pages and treats cleanup failure as terminal rather than hiding it. */
void ReleasePages(void* pages) {
    if (pages && !VirtualFree(pages,0,MEM_RELEASE)) { std::terminate(); }
}
/** @brief Converts only owned fixture addresses to their actual main-image RVAs. */
std::uintptr_t Rva(std::uintptr_t address) {
    return address - reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
}
/** @brief Describes literal fixture slots independently of the production parser and checker. */
std::string Descriptor(std::uintptr_t table, bool wrongMethod) {
    return "{\"rva\":" + std::to_string(Rva(table)) + ",\"entries\":[{\"offset\":0,\"rva\":" +
        std::to_string(Rva(reinterpret_cast<std::uintptr_t>(wrongMethod ? &Second : &First))) +
        "},{\"offset\":4,\"rva\":" + std::to_string(Rva(reinterpret_cast<std::uintptr_t>(&Second))) + "}]}";
}
/** @brief Exercises real loaded object/table/code addresses without calling any table method. */
void Run() {
    using helen::script::X86VtableBinding;
#if defined(_M_IX86)
    const auto binding = X86VtableBinding::Parse(Descriptor(reinterpret_cast<std::uintptr_t>(Table), false));
    std::uint32_t object = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Table));
    binding.Require(&object);
    const std::array<std::uint32_t,3> payload{object,17,23};
    const auto captured = binding.Capture(const_cast<std::uint32_t*>(payload.data()),sizeof(payload));
    Require(captured.size() == sizeof(payload) && std::memcmp(captured.data(),payload.data(),sizeof(payload)) == 0);
    SYSTEM_INFO system{};
    GetSystemInfo(&system);
    const std::size_t pageSize = system.dwPageSize;
    std::unique_ptr<void,decltype(&ReleasePages)> pages(VirtualAlloc(nullptr,pageSize*2,MEM_RESERVE,PAGE_NOACCESS),ReleasePages);
    Require(pages.get() != nullptr && VirtualAlloc(pages.get(),pageSize,MEM_COMMIT,PAGE_READWRITE) == pages.get());
    auto* edge = static_cast<std::byte*>(pages.get()) + pageSize - sizeof(object);
    std::memcpy(edge,&object,sizeof(object));
    Require(binding.Capture(edge,sizeof(object)).size() == sizeof(object));
    bool boundaryRejected = false;
    try { (void)binding.Capture(edge,8); } catch (const std::runtime_error&) { boundaryRejected = true; }
    Require(boundaryRejected);
    for (std::size_t invalidSize : {std::size_t{0},std::size_t{3},std::size_t{65537}}) {
        bool rejected = false;
        try { (void)binding.Capture(&object,invalidSize); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
    for (bool writable : {false, true}) {
        const auto invalid = X86VtableBinding::Parse(Descriptor(reinterpret_cast<std::uintptr_t>(writable ? WritableTable : Table), !writable));
        object = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(writable ? WritableTable : Table));
        bool rejected = false;
        try { invalid.Require(&object); } catch (const std::runtime_error&) { rejected = true; }
        Require(rejected);
    }
    object = 0;
    bool wrongTable = false;
    try { binding.Require(&object); } catch (const std::runtime_error&) { wrongTable = true; }
    Require(wrongTable);
    bool wrongCapture = false;
    try { (void)binding.Capture(&object,sizeof(object)); } catch (const std::runtime_error&) { wrongCapture = true; }
    Require(wrongCapture);
    for (const char* json : {"{}", R"({"rva":1,"entries":[]})",
        R"({"rva":1,"entries":[{"offset":1,"rva":2}]})",
        R"({"rva":1,"entries":[{"offset":0,"rva":2},{"offset":0,"rva":3}]})",
        R"({"rva":1,"entries":[{"offset":0,"rva":0}]})"}) {
        bool rejected = false;
        try { (void)X86VtableBinding::Parse(json); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
#else
    bool rejected = false;
    try { (void)X86VtableBinding::Parse(Descriptor(reinterpret_cast<std::uintptr_t>(Table), false)); }
    catch (const std::runtime_error&) { rejected = true; }
    Require(rejected);
#endif
}
/** @brief Parses a selected pack declaration without resolving its foreign game addresses. */
void Candidate(const char* path) {
    std::ifstream file(path,std::ios::binary | std::ios::ate);
    Require(static_cast<bool>(file));
    const auto size = file.tellg();
    Require(size > 0 && size <= 8192);
    std::string json(static_cast<std::size_t>(size),'\0');
    file.seekg(0);
    Require(static_cast<bool>(file.read(json.data(),static_cast<std::streamsize>(size))));
    (void)helen::script::X86VtableBinding::Parse(json);
    std::cout << "VTABLE_CANDIDATE_PARSE_PASS\n";
}
}
/** @brief Verifies only fixture memory and suppresses crash dialogs process-locally. */
int main(int argc, char** argv) {
    SetErrorMode(0x8003);
    try {
        Require(argc >= 1 && argc <= 3);
        Run();
        for (int index = 1; index < argc; ++index) { Candidate(argv[index]); }
        std::cout << "X86_VTABLE_BINDING_PASS\n";
        return 0;
    }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
