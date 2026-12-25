#include "X86ConfigCacheReload.h"
#include "X86ConfigCacheAccess.h"
#include "LiveIniGrant.h"
#include "ConfigPayloadField.h"
#include "Int32PayloadLayout.h"
#include "EngineThreadFixture.h"
#include <HelenHook/JsonParser.h>
#include <windows.h>
#include <cstring>
#include <array>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <thread>

namespace {
/** @brief Owned cache receiver passed in ECX to the find fixture. */
int Cache = 17;
/** @brief Owned file receiver whose contents prove that the read fixture actually executed. */
int File = 3;
/** @brief Main-image cache slot can be replaced by the fixture to test identity refusal. */
void* CacheSlot = &Cache;
/** @brief Engine-style inline filename buffer used by the composed native access descriptor. */
wchar_t Filename[12] = L"fixture.ini";
/** @brief Selects success, missing file, cache changes in find/read, or an inaccessible file receiver. */
int Mode = 0;
/** @brief Counts find entries to detect premature invocation on invalid contracts. */
int FindCalls = 0;
/** @brief Counts read entries to prove missing-file refusal does not proceed with mutation. */
int ReadCalls = 0;
/** @brief Counts actual getter entries to prove malformed payload batches fail before any engine call. */
int GetterCalls = 0;
/** @brief Keeps assertions active in optimized fixture builds. */
void Require(bool condition) {
    if (!condition) { throw std::runtime_error("Config reload assertion failed"); }
}
/** @brief x86 ABI-compatible find verifies receiver, exact filename and the required no-create flag. */
__declspec(noinline) void* __fastcall Find(void* receiver, void*, const wchar_t* filename, int create) {
    ++FindCalls;
    Require(receiver == &Cache && std::wstring(filename) == L"fixture.ini" && create == 0);
    if (Mode == 1) { return nullptr; }
    if (Mode == 2) { CacheSlot = nullptr; }
    if (Mode == 4) { return reinterpret_cast<void*>(1); }
    if (Mode == 5) { helen::script::EngineThreadFixture::Initialized = 0; }
    return &File;
}
/** @brief x86 ABI-compatible read mutates only owned fixture state and optionally replaces the cache. */
__declspec(noinline) void __fastcall Read(void* receiver, void*, const wchar_t* filename) {
    ++ReadCalls;
    Require(receiver == &File && std::wstring(filename) == L"fixture.ini");
    File = 9;
    if (Mode == 3) { CacheSlot = nullptr; }
    if (Mode == 6) { helen::script::EngineThreadFixture::Initialized = 0; }
}
/** @brief Describes compiled fixture code; literal code-byte validation remains independently covered by resolver tests. */
std::string CodeJson(std::uintptr_t address) {
    unsigned char bytes[16];
    std::memcpy(bytes, reinterpret_cast<const void*>(address), sizeof(bytes));
    std::string hex;
    for (unsigned char byte : bytes) { hex += "0123456789ABCDEF"[byte >> 4]; hex += "0123456789ABCDEF"[byte & 15]; }
    return "{\"rva\":" +
        std::to_string(address - reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))) + ",\"expectedBytes\":\"" + hex + "\"}";
}
/** @brief Parses the actual fixture code descriptor through the production binding parser. */
helen::script::MainImageCodeBinding Code(std::uintptr_t address) {
    return helen::script::MainImageCodeBinding::Parse(CodeJson(address));
}
/** @brief Integer getter observes the state changed by reload rather than manufacturing an acknowledgment. */
__declspec(noinline) int __fastcall GetInteger(void* receiver, void*, const wchar_t* section, const wchar_t* key,
    int* output, const wchar_t* filename) {
    ++GetterCalls;
    Require(receiver == &Cache && std::wstring(section) == L"Section" && std::wstring(key) == L"Value" && std::wstring(filename) == L"fixture.ini");
    *output = File;
    return 1;
}
/** @brief Boolean getter provides canonical state from the same owned cache for composed-reader coverage. */
__declspec(noinline) int __fastcall GetBoolean(void* receiver, void*, const wchar_t* section, const wchar_t* key,
    int* output, const wchar_t* filename) {
    ++GetterCalls;
    Require(receiver == &Cache && std::wstring(section) == L"Section" && std::wstring(key) == L"Enabled" && std::wstring(filename) == L"fixture.ini");
    *output = File == 9 ? 1 : 0;
    if (Mode == 7) { return 0; }
    if (Mode == 8) { CacheSlot = nullptr; }
    return 1;
}
/** @brief Supplies code, cache and filename roles to the actual production composition parser. */
std::string AccessJson() {
    return "{\"cache\":{\"rva\":" +
        std::to_string(reinterpret_cast<std::uintptr_t>(&CacheSlot) - reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))) +
        "},\"filename\":{\"rva\":" +
        std::to_string(reinterpret_cast<std::uintptr_t>(Filename) - reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))) +
        ",\"capacity\":12},\"getBoolean\":" + CodeJson(reinterpret_cast<std::uintptr_t>(&GetBoolean)) +
        ",\"getInteger\":" + CodeJson(reinterpret_cast<std::uintptr_t>(&GetInteger)) +
        ",\"findFile\":" + CodeJson(reinterpret_cast<std::uintptr_t>(&Find)) +
        ",\"readFile\":" + CodeJson(reinterpret_cast<std::uintptr_t>(&Read)) +
        ",\"ownerThread\":" + helen::script::EngineThreadFixture::Json() + "}";
}
/** @brief Proves descriptor parsing is nonmutating and reload changes actual subsequent getter results. */
void Composition() {
    File = 3;
    const int before = FindCalls;
    const auto access = helen::script::X86ConfigCacheAccess::Parse(AccessJson());
    Require(FindCalls == before && File == 3);
    const std::wstring filename = access.Filename.Capture();
    Require(filename == L"fixture.ini");
    Require(access.Reader.ReadInteger(L"Section", L"Value", filename) == 3);
    Require(!access.Reader.ReadBoolean(L"Section", L"Enabled", filename));
    const auto declaration = helen::JsonParser::Parse(R"({"kind":"session-ini","route":"fixture-session","allowedMask":3,"fields":[
        {"section":"Section","key":"Value","minimum":0,"maximum":16,"format":"integer"},
        {"section":"Section","key":"Enabled","minimum":0,"maximum":1,"format":"boolean"}]})");
    Require(static_cast<bool>(declaration));
    const helen::script::LiveIniGrant grant(*declaration);
    Require(access.Reader.ReadFields(grant.Fields, filename) == std::vector<std::int32_t>{3, 0});
    const auto layout = helen::script::Int32PayloadLayout::Parse(R"({"byteSize":12,"fields":[
        {"id":12,"offset":0,"writable":true},{"id":63,"offset":8,"writable":false}]})");
    const auto links = helen::script::ConfigPayloadField::Parse(R"({"fields":[
        {"payloadField":12,"section":"Section","key":"Value","minimum":0,"maximum":16,"format":"integer"},
        {"payloadField":63,"section":"Section","key":"Enabled","minimum":0,"maximum":1,"format":"boolean"}]})");
    const std::array<std::int32_t,3> initial{3,777,0};
    access.Reader.RequirePayload(links, layout, std::as_bytes(std::span(initial)), filename);
    access.Reloader.Reload(filename);
    Require(access.Reader.ReadInteger(L"Section", L"Value", filename) == 9);
    Require(access.Reader.ReadBoolean(L"Section", L"Enabled", filename));
    Require(access.Reader.ReadFields(grant.Fields, filename) == std::vector<std::int32_t>{9, 1});
    bool stalePayloadRejected = false;
    try { access.Reader.RequirePayload(links, layout, std::as_bytes(std::span(initial)), filename); }
    catch (const std::runtime_error&) { stalePayloadRejected = true; }
    Require(stalePayloadRejected);
    const std::array<std::int32_t,3> updated{9,777,1};
    access.Reader.RequirePayload(links, layout, std::as_bytes(std::span(updated)), filename);
    const int callsBeforeInvalid = GetterCalls;
    const std::vector<std::vector<helen::script::ConfigPayloadField>> invalidLinks{
        {}, {links[0],links[0]}, {links[0],{grant.Fields[1],62}},
        std::vector<helen::script::ConfigPayloadField>(32, links[0])};
    for (const auto& invalid : invalidLinks) {
        bool rejected = false;
        try { access.Reader.RequirePayload(invalid, layout, std::as_bytes(std::span(updated)), filename); }
        catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected && GetterCalls == callsBeforeInvalid);
    }
    const std::array<std::int32_t,3> invalidBoolean{9,777,2};
    bool domainRejected = false;
    try { access.Reader.RequirePayload(links, layout, std::as_bytes(std::span(invalidBoolean)), filename); }
    catch (const std::invalid_argument&) { domainRejected = true; }
    Require(domainRejected && GetterCalls == callsBeforeInvalid);
    bool sizeRejected = false;
    try { access.Reader.RequirePayload(links, layout, std::as_bytes(std::span(updated)).first(11), filename); }
    catch (const std::invalid_argument&) { sizeRejected = true; }
    Require(sizeRejected && GetterCalls == callsBeforeInvalid);
    const std::array<std::int32_t,3> wrongReadonly{9,777,0};
    bool readonlyMismatchRejected = false;
    try { access.Reader.RequirePayload(links, layout, std::as_bytes(std::span(wrongReadonly)), filename); }
    catch (const std::runtime_error&) { readonlyMismatchRejected = true; }
    Require(readonlyMismatchRejected);
    for (int mode : {7,8}) {
        Mode = mode;
        bool rejected = false;
        try { access.Reader.RequirePayload(links, layout, std::as_bytes(std::span(updated)), filename); }
        catch (const std::runtime_error&) { rejected = true; }
        CacheSlot = &Cache;
        Mode = 0;
        Require(rejected);
    }
    std::string unknownRole = AccessJson();
    unknownRole.replace(unknownRole.find("getInteger"), 10, "unsupported");
    for (const std::string& invalid : {std::string("{}"), std::string("null"), unknownRole, std::string(16385, ' ')}) {
        bool rejected = false;
        try { (void)helen::script::X86ConfigCacheAccess::Parse(invalid); }
        catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
}
/** @brief Binds only the main-image slot owned by this fixture. */
helen::script::X86MainImagePointerBinding Slot() {
    return helen::script::X86MainImagePointerBinding::Parse("{\"rva\":" +
        std::to_string(reinterpret_cast<std::uintptr_t>(&CacheSlot) - reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))) + "}");
}
/** @brief Exercises bounded native equality-link parsing on both architectures without any engine calls. */
void DeclarationTests() {
    const std::string field = R"({"payloadField":63,"section":"Section","key":"Enabled","minimum":0,"maximum":1,"format":"boolean"})";
    const std::string valid = "{\"fields\":[" + field + "]}";
    const auto parsed = helen::script::ConfigPayloadField::Parse(valid);
    Require(parsed.size() == 1 && parsed[0].PayloadField == 63 && parsed[0].Config.Key == L"Enabled");
    std::vector<std::string> invalid{"", "{}", "null", R"({"fields":[]})", std::string(16385,' '),
        "{\"fields\":[" + field + "," + field + "]}",
        "{\"fields\":[" + field + "],\"extra\":0}"};
    for (const std::string& replacement : {std::string("64"),std::string("-1"),std::string("1.5"),std::string("\"1\"")}) {
        std::string changed = valid;
        changed.replace(changed.find("63"),2,replacement);
        invalid.push_back(changed);
    }
    std::string duplicateKey = field;
    duplicateKey.replace(duplicateKey.find("63"),2,"12");
    duplicateKey.replace(duplicateKey.find("Enabled"),7,"enabled");
    invalid.push_back("{\"fields\":[" + field + "," + duplicateKey + "]}");
    std::string badFormat = valid;
    badFormat.replace(badFormat.find("boolean"),7,"float");
    invalid.push_back(badFormat);
    for (const std::string& json : invalid) {
        bool rejected = false;
        try { (void)helen::script::ConfigPayloadField::Parse(json); }
        catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
}
/** @brief Tests the actual fixed-ABI adapter rather than invoking the fixture callbacks directly. */
void Run() {
    using helen::script::X86ConfigCacheReload;
    using helen::script::EngineThreadFixture;
    EngineThreadFixture::ThreadId = GetCurrentThreadId();
    DeclarationTests();
#if defined(_M_IX86)
    X86ConfigCacheReload reload(Code(reinterpret_cast<std::uintptr_t>(&Find)), Code(reinterpret_cast<std::uintptr_t>(&Read)), Slot(), EngineThreadFixture::Binding());
    EngineThreadFixture::Initialized = 0;
    bool uninitializedRejected = false;
    try { reload.Reload(L"fixture.ini"); } catch (const std::runtime_error&) { uninitializedRejected = true; }
    EngineThreadFixture::Initialized = 1;
    Require(uninitializedRejected && FindCalls == 0 && ReadCalls == 0);
    reload.Reload(L"fixture.ini");
    Require(File == 9 && FindCalls == 1 && ReadCalls == 1);
    for (int mode : {1, 2, 3, 4, 5, 6}) {
        File = 3;
        Mode = mode;
        const int before = ReadCalls;
        bool rejected = false;
        try { reload.Reload(L"fixture.ini"); } catch (const std::runtime_error&) { rejected = true; }
        CacheSlot = &Cache;
        EngineThreadFixture::Initialized = 1;
        Require(rejected && ReadCalls == before + (mode == 3 || mode == 6 ? 1 : 0));
        Require(File == (mode == 3 || mode == 6 ? 9 : 3));
    }
    Mode = 0;
    const int before = FindCalls;
    for (const std::wstring& name : {std::wstring(), std::wstring(L"bad\0name", 8), std::wstring(32768, L'x')}) {
        bool rejected = false;
        try { reload.Reload(name); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected && FindCalls == before);
    }
    bool foreignRejected = false;
    std::thread foreign([&] {
        try { reload.Reload(L"fixture.ini"); } catch (const std::logic_error&) { foreignRejected = true; }
    });
    foreign.join();
    Require(foreignRejected && FindCalls == before);
    const auto invalidCode = helen::script::MainImageCodeBinding::Parse(R"({"rva":4294967295,"expectedBytes":"90"})");
    for (bool corruptFind : {false, true}) {
        X86ConfigCacheReload invalid(corruptFind ? invalidCode : Code(reinterpret_cast<std::uintptr_t>(&Find)),
            corruptFind ? Code(reinterpret_cast<std::uintptr_t>(&Read)) : invalidCode, Slot(), EngineThreadFixture::Binding());
        bool rejected = false;
        try { invalid.Reload(L"fixture.ini"); } catch (const std::runtime_error&) { rejected = true; }
        Require(rejected && FindCalls == before);
    }
    Composition();
#else
    bool rejected = false;
    try { X86ConfigCacheReload reload(Code(reinterpret_cast<std::uintptr_t>(&Find)), Code(reinterpret_cast<std::uintptr_t>(&Read)), Slot(), EngineThreadFixture::Binding()); }
    catch (const std::runtime_error&) { rejected = true; }
    Require(rejected && FindCalls == 0 && ReadCalls == 0);
    rejected = false;
    try { Composition(); } catch (const std::runtime_error&) { rejected = true; }
    Require(rejected && FindCalls == 0 && ReadCalls == 0);
#endif
}
/** @brief Validates an explicit pack artifact without resolving its foreign executable addresses or calling the engine. */
void ParseCandidate(const char* path) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    Require(static_cast<bool>(input));
    const std::streamoff size = input.tellg();
    Require(size > 0 && size <= 16384);
    std::string json(static_cast<std::size_t>(size), '\0');
    input.seekg(0);
    Require(static_cast<bool>(input.read(json.data(), static_cast<std::streamsize>(size))));
    const auto access = helen::script::X86ConfigCacheAccess::Parse(json);
    (void)access;
    std::cout << "CONFIG_ACCESS_CANDIDATE_PARSE_PASS\n";
}
}
/** @brief Runs owned native fixtures without game access or crash dialogs. */
int main(int argc, char** argv) {
    SetErrorMode(0x8003);
    try {
        Require(argc == 1 || argc == 2);
        Run();
        if (argc == 2) { ParseCandidate(argv[1]); }
        std::cout << "X86_CONFIG_CACHE_RELOAD_PASS\n";
        return 0;
    }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
