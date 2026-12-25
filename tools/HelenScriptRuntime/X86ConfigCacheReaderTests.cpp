#include "X86ConfigCacheReader.h"
#include "IniNumericBinding.h"
#include "EngineThreadFixture.h"
#include <windows.h>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <thread>

namespace {
/** @brief Counts actual ABI entries so rejected calls cannot silently enter native code. */
int Calls = 0;
/** @brief Required receiver identity owned by this fixture for the entire test. */
int Cache = 17;
/** @brief Owned main-image slot supplies the receiver through the same binding used by a native recipe. */
void* CacheSlot = &Cache;
/** @brief Retains assertions in optimized builds. */
void Require(bool value) {
    if (!value) { throw std::runtime_error("Config reader assertion failed"); }
}
/** @brief ABI-compatible x86 callee checks ECX and all four stack arguments; EDX is intentionally unused. */
__declspec(noinline) int __fastcall Getter(void* receiver, void*, const wchar_t* section,
    const wchar_t* key, int* output, const wchar_t* filename) {
    ++Calls;
    Require(receiver == &Cache && std::wstring(section) == L"Section" && std::wstring(filename) == L"fixture.ini");
    const std::wstring name(key);
    if (name == L"Missing") { return 0; }
    if (name == L"MissingReplaced") { CacheSlot = nullptr; return 0; }
    if (name == L"MissingThreadChanged") { helen::script::EngineThreadFixture::Initialized = 0; return 0; }
    if (name == L"Off") { *output = 0; }
    else if (name == L"On") { *output = 1; }
    else if (name == L"Invalid") { *output = 2; }
    else if (name == L"Replace") { CacheSlot = nullptr; *output = 1; }
    else { throw std::runtime_error("Integer routed to Boolean getter"); }
    return 1;
}
/** @brief Distinct integer entry detects selecting the wrong getter, while preserving signed output. */
__declspec(noinline) int __fastcall IntegerGetter(void* receiver, void*, const wchar_t* section,
    const wchar_t* key, int* output, const wchar_t* filename) {
    ++Calls;
    Require(receiver == &Cache && std::wstring(section) == L"Section" && std::wstring(filename) == L"fixture.ini");
    if (std::wstring(key) == L"Missing") { return 0; }
    if (std::wstring(key) == L"Zero") { *output = 0; return 1; }
    Require(std::wstring(key) == L"Integer");
    *output = -2147483647 - 1;
    return 1;
}
/** @brief Locates this compiled fixture only; independent byte matching is tested by the resolver suite. */
helen::script::MainImageCodeBinding Binding(std::uintptr_t address) {
    unsigned char bytes[16];
    std::memcpy(bytes, reinterpret_cast<const void*>(address), sizeof(bytes));
    std::string hex;
    for (unsigned char byte : bytes) { hex += "0123456789ABCDEF"[byte >> 4]; hex += "0123456789ABCDEF"[byte & 15]; }
    return helen::script::MainImageCodeBinding::Parse("{\"rva\":" +
        std::to_string(address - reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))) + ",\"expectedBytes\":\"" + hex + "\"}");
}
/** @brief Resolves the fixture's actual image slot rather than passing a raw receiver to the reader. */
helen::script::X86MainImagePointerBinding CacheBinding() {
    return helen::script::X86MainImagePointerBinding::Parse("{\"rva\":" +
        std::to_string(reinterpret_cast<std::uintptr_t>(&CacheSlot) - reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))) + "}");
}
/** @brief Exercises native invocation, strict value handling and rejection before foreign-thread entry. */
void Run() {
    using helen::script::X86ConfigCacheReader;
    using helen::script::EngineThreadFixture;
    EngineThreadFixture::ThreadId = GetCurrentThreadId();
#if defined(_M_IX86)
    X86ConfigCacheReader reader(Binding(reinterpret_cast<std::uintptr_t>(&Getter)), Binding(reinterpret_cast<std::uintptr_t>(&IntegerGetter)), CacheBinding(), EngineThreadFixture::Binding());
    EngineThreadFixture::Initialized = 0;
    bool engineUnavailable = false;
    try { (void)reader.ReadBoolean(L"Section", L"On", L"fixture.ini"); }
    catch (const std::runtime_error&) { engineUnavailable = true; }
    EngineThreadFixture::Initialized = 1;
    Require(engineUnavailable && Calls == 0);
    const auto identity = reader.CaptureIdentity();
    reader.RequireIdentity(identity);
    int replacementCache = Cache;
    CacheSlot = &replacementCache;
    bool replacedIdentity = false;
    try { reader.RequireIdentity(identity); } catch (const std::runtime_error&) { replacedIdentity = true; }
    CacheSlot = &Cache;
    Require(replacedIdentity && Calls == 0);
    X86ConfigCacheReader otherReader(Binding(reinterpret_cast<std::uintptr_t>(&Getter)), Binding(reinterpret_cast<std::uintptr_t>(&IntegerGetter)), CacheBinding(), EngineThreadFixture::Binding());
    bool foreignIdentity = false;
    try { otherReader.RequireIdentity(identity); } catch (const std::invalid_argument&) { foreignIdentity = true; }
    Require(foreignIdentity && Calls == 0);
    Require(reader.ReadBoolean(L"Section", L"On", L"fixture.ini"));
    Require(!reader.ReadBoolean(L"Section", L"Off", L"fixture.ini"));
    Require(reader.ReadInteger(L"Section", L"Integer", L"fixture.ini") == (-2147483647 - 1));
    const std::vector<helen::script::IniNumericBinding> fields{
        {L"Section", L"On", 0, 1, helen::script::IniNumberFormat::Boolean},
        {L"Section", L"Integer", 1, 16, helen::script::IniNumberFormat::Integer},
        {L"Section", L"Off", 0, 1, helen::script::IniNumberFormat::Boolean}};
    Require(reader.ReadField(fields[1], L"fixture.ini") == (-2147483647 - 1));
    Require(reader.ReadFields(fields, L"fixture.ini") == std::vector<std::int32_t>{1, (-2147483647 - 1), 0});
    const helen::script::IniNumericBinding canonicalWrite(L"Section", L"Zero", 1, 16,
        helen::script::IniNumberFormat::Integer, std::vector<std::int32_t>{1,2,4,8,16});
    Require(reader.ReadField(canonicalWrite, L"fixture.ini") == 0);
    for (helen::script::IniNumberFormat format : {helen::script::IniNumberFormat::Boolean, helen::script::IniNumberFormat::Integer}) {
        const helen::script::IniNumericBinding missing(L"Section", L"Missing", 0, 1, format);
        Require(!reader.ReadAvailableField(missing, L"fixture.ini").has_value());
        Require(reader.ReadAvailableField(fields[0], L"fixture.ini") == 1);
    }
    Require(reader.ReadAvailableField(fields[2], L"fixture.ini") == 0);
    Require(reader.ReadAvailableField(canonicalWrite, L"fixture.ini") == 0);
    for (const wchar_t* key : {L"Invalid", L"Replace", L"MissingReplaced", L"MissingThreadChanged"}) {
        const helen::script::IniNumericBinding invalid(L"Section", key, 0, 1, helen::script::IniNumberFormat::Boolean);
        bool rejected = false;
        try { (void)reader.ReadAvailableField(invalid, L"fixture.ini"); }
        catch (const std::runtime_error&) { rejected = true; }
        CacheSlot = &Cache;
        EngineThreadFixture::Initialized = 1;
        Require(rejected);
    }
    bool rawNotWritable = false;
    try { (void)canonicalWrite.Encode(0); } catch (const std::invalid_argument&) { rawNotWritable = true; }
    Require(rawNotWritable);
    Require(reader.ReadFields(std::vector<helen::script::IniNumericBinding>(31, fields[0]), L"fixture.ini") ==
        std::vector<std::int32_t>(31, 1));
    const int beforeInvalidBatch = Calls;
    for (std::size_t count : {std::size_t{0}, std::size_t{32}}) {
        const std::vector<helen::script::IniNumericBinding> invalid(count, fields[0]);
        bool rejected = false;
        try { (void)reader.ReadFields(invalid, L"fixture.ini"); }
        catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected && Calls == beforeInvalidBatch);
    }
    const std::vector<helen::script::IniNumericBinding> missingFields{
        fields[0], {L"Section", L"Missing", 0, 1, helen::script::IniNumberFormat::Boolean}, fields[2]};
    bool incompleteRejected = false;
    try { (void)reader.ReadFields(missingFields, L"fixture.ini"); }
    catch (const std::runtime_error&) { incompleteRejected = true; }
    Require(incompleteRejected && Calls == beforeInvalidBatch + 2);
    const std::vector<helen::script::IniNumericBinding> replacedFields{
        fields[0], {L"Section", L"Replace", 0, 1, helen::script::IniNumberFormat::Boolean}, fields[2]};
    bool batchIdentityRejected = false;
    try { (void)reader.ReadFields(replacedFields, L"fixture.ini"); }
    catch (const std::runtime_error&) { batchIdentityRejected = true; }
    CacheSlot = &Cache;
    Require(batchIdentityRejected && Calls == beforeInvalidBatch + 4);
    for (const wchar_t* key : {L"Missing", L"Invalid"}) {
        bool rejected = false;
        try { (void)reader.ReadBoolean(L"Section", key, L"fixture.ini"); }
        catch (const std::runtime_error&) { rejected = true; }
        Require(rejected);
    }
    bool missingInteger = false;
    try { (void)reader.ReadInteger(L"Section", L"Missing", L"fixture.ini"); }
    catch (const std::runtime_error&) { missingInteger = true; }
    Require(missingInteger);
    bool changedDuringRead = false;
    try { (void)reader.ReadBoolean(L"Section", L"Replace", L"fixture.ini"); }
    catch (const std::runtime_error&) { changedDuringRead = true; }
    CacheSlot = &Cache;
    Require(changedDuringRead);
    const int before = Calls;
    bool foreignRejected = false;
    std::thread foreign([&] {
        try { (void)reader.ReadInteger(L"Section", L"Integer", L"fixture.ini"); }
        catch (const std::logic_error&) { foreignRejected = true; }
    });
    foreign.join();
    Require(foreignRejected && Calls == before);
    bool foreignBatchRejected = false;
    std::thread foreignBatch([&] {
        try { (void)reader.ReadFields(fields, L"fixture.ini"); }
        catch (const std::logic_error&) { foreignBatchRejected = true; }
    });
    foreignBatch.join();
    Require(foreignBatchRejected && Calls == before);
    bool foreignAvailableRejected = false;
    std::thread foreignAvailable([&] {
        try { (void)reader.ReadAvailableField(fields[0], L"fixture.ini"); }
        catch (const std::logic_error&) { foreignAvailableRejected = true; }
    });
    foreignAvailable.join();
    Require(foreignAvailableRejected && Calls == before);
    bool invalidRejected = false;
    CacheSlot = nullptr;
    try { (void)reader.ReadInteger(L"Section", L"Integer", L"fixture.ini"); }
    catch (const std::runtime_error&) { invalidRejected = true; }
    CacheSlot = &Cache;
    Require(invalidRejected && Calls == before);
    const auto invalidCode = helen::script::MainImageCodeBinding::Parse(R"({"rva":4294967295,"expectedBytes":"90"})");
    for (bool corruptBoolean : {false, true}) {
        X86ConfigCacheReader invalidReader(
            corruptBoolean ? invalidCode : Binding(reinterpret_cast<std::uintptr_t>(&Getter)),
            corruptBoolean ? Binding(reinterpret_cast<std::uintptr_t>(&IntegerGetter)) : invalidCode, CacheBinding(), EngineThreadFixture::Binding());
        bool rejected = false;
        try { (void)invalidReader.ReadBoolean(L"Section", L"On", L"fixture.ini"); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected && Calls == before);
        rejected = false;
        try { (void)invalidReader.ReadAvailableField(fields[0], L"fixture.ini"); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected && Calls == before);
    }
    for (const std::wstring& section : {std::wstring(), std::wstring(L"bad\0section", 11), std::wstring(32768, L'x')}) {
        bool rejected = false;
        try { (void)reader.ReadInteger(section, L"Integer", L"fixture.ini"); }
        catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected && Calls == before);
    }
#else
    bool rejected = false;
    try { X86ConfigCacheReader reader(Binding(reinterpret_cast<std::uintptr_t>(&Getter)), Binding(reinterpret_cast<std::uintptr_t>(&IntegerGetter)), CacheBinding(), EngineThreadFixture::Binding()); }
    catch (const std::runtime_error&) { rejected = true; }
    Require(rejected && Calls == 0);
#endif
}
}
/** @brief Runs only owned fixture functions, with crash dialogs disabled process-locally. */
int main() {
    SetErrorMode(0x8003);
    try { Run(); std::cout << "X86_CONFIG_CACHE_READER_PASS\n"; return 0; }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
