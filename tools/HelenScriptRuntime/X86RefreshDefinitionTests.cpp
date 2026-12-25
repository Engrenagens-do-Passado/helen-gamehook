#include "X86RefreshDefinition.h"
#include <windows.h>
#include <array>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
/** @brief Owned image code bytes are identity evidence only and are never executed. */
#pragma section(".hhcode",read,execute)
__declspec(allocate(".hhcode")) const unsigned char Code[10]{0x85,0xc0,0x0f,0x84,1,0,0,0,0x90,0xc3};
/** @brief Ordinary data cannot become a native return destination. */
const std::uint32_t Data = 1;
/** @brief Keeps fixture assertions active in Release builds. */
void Require(bool value) { if (!value) { throw std::runtime_error("Refresh definition fixture failed"); } }
/** @brief Reads the explicit bounded pack declaration without loading a game image. */
std::string Read(const char* path) {
    std::ifstream file(path,std::ios::binary | std::ios::ate);
    Require(static_cast<bool>(file));
    const auto size = file.tellg();
    Require(size > 0 && size <= 16384);
    std::string result(static_cast<std::size_t>(size),'\0');
    file.seekg(0);
    Require(static_cast<bool>(file.read(result.data(),size)));
    return result;
}
/** @brief Mutates only a copied fixture document for exact refusal tests. */
std::string Replace(std::string value, std::string_view before, std::string_view after) {
    const auto at = value.find(before);
    Require(at != std::string::npos);
    value.replace(at,before.size(),after);
    return value;
}
/** @brief Defines owned native code destinations with an independently assembled TEST/JE shape. */
std::string Fixture(std::uint32_t returnRva) {
    const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    const auto rva = reinterpret_cast<std::uintptr_t>(Code)-base;
    return "{\"site\":{\"rva\":"+std::to_string(rva)+",\"expectedBytes\":\"85c00f8401000000\"},\"skipRva\":"+
        std::to_string(rva+9)+",\"rebuildRva\":"+std::to_string(rva+8)+
        ",\"deviceOffset\":16,\"returnRvas\":["+std::to_string(returnRva)+"],\"frameOffsets\":[4,12]}";
}
/** @brief Verifies actual pack parsing, strict bridge semantics and native-only code destination resolution. */
void Run(const char* path) {
    using namespace helen::script;
    const auto actual = X86RefreshDefinition::Parse(Read(path));
    Require(actual.Site.Rva == 11167142 && actual.SkipRva == 11170696 && actual.RebuildRva == 11167150 && actual.DeviceOffset == 16);
    Require(actual.ReturnRvas == std::vector<std::uint32_t>{11182319,9157245,11236194,11245051});
    Require(actual.FrameOffsets == std::vector<std::uint32_t>{4,12,76,132,204});
    const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    const auto returnRva = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Code+9)-base);
    const auto document = Fixture(returnRva);
    for (const auto& invalid : {
        std::string("{}"),std::string(16385,' '),
        Replace(document,"85c00f8401000000","85c90f8401000000"),
        Replace(document,"85c00f8401000000","85c00f8501000000"),
        Replace(document,"85c00f8401000000","85c00f8400000000"),
        Replace(document,"85c00f8401000000","85c00f84f9ffffff"),
        Replace(document,"\"deviceOffset\":16","\"deviceOffset\":3"),
        Replace(document,"\"frameOffsets\":[4,12]","\"frameOffsets\":[4,4]"),
        Replace(document,"\"frameOffsets\":[4,12]","\"frameOffsets\":[4]"),
        Replace(document,"\"frameOffsets\":[4,12]","\"frameOffsets\":[4,4096]")}) {
        bool rejected = false;
        try { (void)X86RefreshDefinition::Parse(invalid); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
    const auto owned = X86RefreshDefinition::Parse(document);
    const std::string skip = "\"skipRva\":"+std::to_string(owned.SkipRva);
    const auto overlap = Replace(Replace(document,"85c00f8401000000","85c00f84f9ffffff"),skip,
        "\"skipRva\":"+std::to_string(owned.Site.Rva+1));
    const auto noDecision = Replace(Replace(document,"85c00f8401000000","85c00f8400000000"),skip,
        "\"skipRva\":"+std::to_string(owned.RebuildRva));
    for (const auto& invalid : {overlap,noDecision,
        Replace(document,"\"returnRvas\":["+std::to_string(returnRva)+"]","\"returnRvas\":[1.5]"),
        Replace(document,"\"returnRvas\":["+std::to_string(returnRva)+"]","\"returnRvas\":[]")}) {
        bool rejected = false;
        try { (void)X86RefreshDefinition::Parse(invalid); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
    const auto backward = X86RefreshDefinition::Parse(Replace(Replace(document,"85c00f8401000000","85c00f84f0ffffff"),skip,
        "\"skipRva\":"+std::to_string(owned.Site.Rva-8)));
    Require(backward.SkipRva == owned.Site.Rva-8);
    const auto uppercase = X86RefreshDefinition::Parse(Replace(document,"85c00f8401000000","85C00F8401000000"));
    Require(uppercase.Site.Resolve() == reinterpret_cast<std::uintptr_t>(Code));
    Require(owned.Site.Resolve() == reinterpret_cast<std::uintptr_t>(Code));
#if defined(_M_IX86)
    Require(owned.ResolveSkip() == reinterpret_cast<std::uintptr_t>(Code+9));
    Require(owned.ResolveRebuild() == reinterpret_cast<std::uintptr_t>(Code+8));
    const auto chain = owned.ResolveReturnChain();
    std::array<std::uint32_t,4> words{0,static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Code+9)),0,55};
    const auto frame = reinterpret_cast<std::uintptr_t>(words.data());
    Require(chain.Matches(frame,frame+12,frame,frame+sizeof(words),55));
    const auto wrong = X86RefreshDefinition::Parse(Fixture(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&Data)-base)));
    bool dataRejected = false;
    try { (void)wrong.ResolveReturnChain(); } catch (const std::runtime_error&) { dataRejected = true; }
    Require(dataRejected);
#else
    bool unsupported = false;
    try { (void)owned.ResolveReturnChain(); } catch (const std::runtime_error&) { unsupported = true; }
    Require(unsupported);
#endif
}
}
/** @brief Resolves only owned image data/code and disables process crash dialogs. */
int main(int argc, char** argv) {
    SetErrorMode(0x8003);
    try { Require(argc == 2); Run(argv[1]); std::cout << "X86_REFRESH_DEFINITION_PASS\n"; return 0; }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
