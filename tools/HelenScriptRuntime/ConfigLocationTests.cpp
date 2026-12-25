#include "X86ConfigCacheAccess.h"
#include "X86CountedWideStringBinding.h"
#include "EngineConfigFileBinding.h"
#include "CountedStringFixture.h"
#include "EngineThreadFixture.h"
#include <windows.h>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {
/** @brief Engine-style logical filename remains inline in the fixture image. */
wchar_t Filename[32] = L"../Game/Engine.ini";
/** @brief Native owner slot is populated only while its owned fixture object is alive. */
void* RootSlot = nullptr;
/** @brief Method exists solely for immutable vtable identity comparison, never invocation. */
__declspec(noinline) int Method() { return 17; }
/** @brief Owned immutable table used by the counted-string type check. */
int (*const Table[])() = {&Method};
/** @brief Keeps assertions active in optimized builds. */
void Require(bool condition) {
    if (!condition) { throw std::runtime_error("Config location assertion failed"); }
}
/** @brief Converts an owned image address to a decimal RVA for the actual native parsers. */
std::string Rva(std::uintptr_t address) {
    return std::to_string(address - reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr)));
}
/** @brief Location preflight never resolves/invokes getter code; deliberately unusable code RVAs make accidental invocation fail. */
std::string AccessJson() {
    const std::string code = R"({"rva":1,"expectedBytes":"90"})";
    return "{\"cache\":{\"rva\":" + Rva(reinterpret_cast<std::uintptr_t>(&RootSlot)) +
        "},\"filename\":{\"rva\":" + Rva(reinterpret_cast<std::uintptr_t>(Filename)) +
        ",\"capacity\":32},\"getBoolean\":" + code + ",\"getInteger\":" + code +
        ",\"findFile\":" + code + ",\"readFile\":" + code +
        ",\"ownerThread\":" + helen::script::EngineThreadFixture::Json() + "}";
}
/** @brief Describes the actual owner/table/header fixture without passing a runtime pointer to the location API. */
std::string RootJson() {
    return "{\"owner\":{\"rva\":" + Rva(reinterpret_cast<std::uintptr_t>(&RootSlot)) +
        "},\"dataOffset\":4,\"maximumCount\":32768,\"vtable\":{\"rva\":" + Rva(reinterpret_cast<std::uintptr_t>(Table)) +
        ",\"entries\":[{\"offset\":0,\"rva\":" + Rva(reinterpret_cast<std::uintptr_t>(&Method)) + "}]}}";
}
/** @brief Validates real native string capture plus real file identity while exercising no engine ABI calls. */
void Run(const std::filesystem::path& root) {
    using namespace helen::script;
#if defined(_M_IX86)
    Require(root.is_absolute() && !std::filesystem::exists(root));
    std::filesystem::create_directories(root / "Config");
    const auto original = root / "Config/Engine.ini";
    std::ofstream output(original, std::ios::binary);
    output << "[Section]\nValue=3\n";
    output.close();
    Require(!output.fail());
    std::wstring rootText = root.wstring();
    Require(rootText.size() < 32768);
    tests::CountedStringFixture object(rootText.data(), static_cast<std::int32_t>(rootText.size() + 1), static_cast<std::int32_t>(rootText.size() + 1));
    object.Prefix = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Table));
    RootSlot = &object;
    const auto access = X86ConfigCacheAccess::Parse(AccessJson());
    const auto userRoot = X86CountedWideStringBinding::Parse(RootJson());
    const auto mapping = EngineConfigFileBinding::Parse(R"({"logicalName":"../Game/Engine.ini","relativePath":"Config/Engine.ini"})");
    Require(access.RequireFile(userRoot, mapping, original) == L"../Game/Engine.ini");
    bool wrongOriginal = false;
    try { (void)access.RequireFile(userRoot, mapping, root / "other.ini"); }
    catch (const std::runtime_error&) { wrongOriginal = true; }
    Require(wrongOriginal);
    Filename[0] = L'x';
    bool wrongKey = false;
    try { (void)access.RequireFile(userRoot, mapping, original); } catch (const std::runtime_error&) { wrongKey = true; }
    Filename[0] = L'.';
    Require(wrongKey);
    object.Prefix = 0;
    bool wrongType = false;
    try { (void)access.RequireFile(userRoot, mapping, original); } catch (const std::runtime_error&) { wrongType = true; }
    Require(wrongType);
    RootSlot = nullptr;
#else
    (void)root;
    bool rejected = false;
    try { (void)X86ConfigCacheAccess::Parse(AccessJson()); } catch (const std::runtime_error&) { rejected = true; }
    Require(rejected);
    rejected = false;
    try { (void)X86CountedWideStringBinding::Parse(RootJson()); } catch (const std::runtime_error&) { rejected = true; }
    Require(rejected);
#endif
}
}
/** @brief Uses only a fresh explicit repository fixture path and suppresses native crash dialogs. */
int main(int argc, char** argv) {
    SetErrorMode(0x8003);
    try {
        Require(argc == 2);
        Run(std::filesystem::absolute(argv[1]));
        std::cout << "CONFIG_LOCATION_PREFLIGHT_PASS\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
