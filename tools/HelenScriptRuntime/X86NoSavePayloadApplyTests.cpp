#include "X86NoSavePayloadApply.h"
#include "EngineThreadFixture.h"
#include "MainImagePayloadBinding.h"
#include "X86PayloadApplication.h"
#include "PayloadApplicationTransactionFixture.h"
#include "VerifiedOwnerOperation.h"
#include <array>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <fstream>

namespace {
/** @brief Writable main-image receiver owned by this fixture. */
std::array<std::int32_t, 4> Receiver{17, 0, 0, 0};
/** @brief Tracks actual calls to distinguish rejected operations from mutation. */
int Calls = 0;
/** @brief Read-only image storage must never acquire receiver mutation authority. */
const std::array<std::int32_t, 4> ReadonlyReceiver{1,2,3,4};
/** @brief Simulates engine initialization loss after native mutation, which must not return success. */
bool LoseThread = false;
/** @brief Independent renderer-side values written by the owned ABI fixture. */
std::array<std::int32_t,2> Mirrors{0,0};
/** @brief Zero means this fixture's settings owner is under game control. */
std::int32_t Control = 0;
/** @brief Keeps native call assertions active in Release. */
void Require(bool condition) {
    if (!condition) { throw std::runtime_error("No-save payload Apply assertion failed"); }
}
/** @brief ABI-compatible fixture checks ECX, complete input and the unconditionally disabled save flag. */
__declspec(noinline) void __fastcall ApplyFixture(void* receiver, void*, const void* bytes, int save) {
    const std::array<std::int32_t, 2> expected{23, 41};
    Require(receiver == Receiver.data() && save == 0 && std::memcmp(bytes, expected.data(), sizeof(expected)) == 0);
    ++Calls;
    Receiver[1] = 23;
    Receiver[2] = 41;
    Mirrors = {23,41};
    if (LoseThread) { helen::script::EngineThreadFixture::Initialized = 0; }
}
/** @brief Describes actual owned code and receiver storage through native schema parsing. */
std::string Descriptor(bool invalidCode = false, bool invalidReceiver = false,
    std::uintptr_t receiver = reinterpret_cast<std::uintptr_t>(Receiver.data())) {
    const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    const std::uintptr_t entry = reinterpret_cast<std::uintptr_t>(&ApplyFixture);
    unsigned char bytes[16];
    std::memcpy(bytes, reinterpret_cast<const void*>(entry), sizeof(bytes));
    std::string hex;
    for (unsigned char byte : bytes) { hex += "0123456789ABCDEF"[byte >> 4]; hex += "0123456789ABCDEF"[byte & 15]; }
    return "{\"entry\":{\"rva\":" + std::to_string(invalidCode ? 4294967295u : entry - base) +
        ",\"expectedBytes\":\"" + hex + "\"},\"receiver\":{\"rva\":" +
        std::to_string(invalidReceiver ? 4294967295u : receiver - base) +
        ",\"byteSize\":16},\"payloadBytes\":8}";
}
/** @brief Exercises only owned native calls, preserving explicit unsupported-architecture refusal. */
void Run() {
    using helen::script::EngineThreadFixture;
    using helen::script::X86NoSavePayloadApply;
    EngineThreadFixture::ThreadId = GetCurrentThreadId();
    std::string callerSaveFlag = Descriptor();
    callerSaveFlag.pop_back();
    callerSaveFlag += ",\"save\":1}";
    for (const std::string& invalid : {std::string("{}"), std::string("null"), callerSaveFlag, std::string(8193, ' ')}) {
        bool rejected = false;
        try { (void)X86NoSavePayloadApply::Parse(invalid, EngineThreadFixture::Binding()); }
        catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
    for (const char* size : {"0", "3", "65537", "8.5"}) {
        std::string invalid = Descriptor();
        const std::string needle = "\"payloadBytes\":8";
        invalid.replace(invalid.find(needle), needle.size(), std::string("\"payloadBytes\":") + size);
        bool rejected = false;
        try { (void)X86NoSavePayloadApply::Parse(invalid, EngineThreadFixture::Binding()); }
        catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
#if defined(_M_IX86)
    const auto apply = X86NoSavePayloadApply::Parse(Descriptor(), EngineThreadFixture::Binding());
    Require(Calls == 0 && Receiver[1] == 0);
    const auto source = helen::script::MainImagePayloadBinding::Parse("{\"rva\":" +
        std::to_string(reinterpret_cast<std::uintptr_t>(Receiver.data() + 1) -
            reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))) + "}",
        helen::script::Int32PayloadLayout::Parse(R"({"byteSize":8,"fields":[
            {"id":0,"offset":0,"writable":true},{"id":1,"offset":4,"writable":true}]})"), EngineThreadFixture::Binding());
    const auto baseline = source.Capture();
    Require(source.Layout.Read(baseline, 0) == 0 && source.Layout.Read(baseline, 1) == 0);
    const std::array<double, 2> selectedValues{23, 41};
    const auto bytes = source.Layout.BuildSelected(baseline, selectedValues, 3);
    const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    const auto control = helen::script::MainImagePayloadBinding::Parse("{\"rva\":"+
        std::to_string(reinterpret_cast<std::uintptr_t>(&Control)-base)+"}",
        helen::script::Int32PayloadLayout::Parse(R"({"byteSize":4,"fields":[{"id":0,"offset":0,"writable":false}]})"),EngineThreadFixture::Binding());
    const auto mirrors = helen::script::MainImagePayloadBinding::Parse("{\"rva\":"+
        std::to_string(reinterpret_cast<std::uintptr_t>(Mirrors.data())-base)+"}",
        helen::script::Int32PayloadLayout::Parse(R"({"byteSize":8,"fields":[{"id":0,"offset":0,"writable":false},{"id":1,"offset":4,"writable":false}]})"),EngineThreadFixture::Binding());
    const helen::script::X86PayloadApplication application(apply,source,control,0,mirrors,3);
    const auto oversizedSource = helen::script::MainImagePayloadBinding::Parse("{\"rva\":"+
        std::to_string(reinterpret_cast<std::uintptr_t>(Receiver.data()+1)-base)+"}",
        helen::script::Int32PayloadLayout::Parse(R"({"byteSize":12,"fields":[{"id":0,"offset":0,"writable":true}]})"),EngineThreadFixture::Binding());
    const helen::script::X86PayloadApplication inconsistent(apply,oversizedSource,control,0,mirrors,3);
    bool inconsistentExtent = false;
    try { inconsistent.RequireReady(oversizedSource.Capture(),bytes); } catch (const std::invalid_argument&) { inconsistentExtent = true; }
    Require(inconsistentExtent && Calls == 0);
    Control = 1;
    bool busy = false;
    try { application.Apply(baseline,bytes); } catch (const std::runtime_error&) { busy = true; }
    Control = 0;
    Require(busy && Calls == 0 && source.Capture() == baseline);
    Receiver[1] = 1;
    bool stale = false;
    try { application.Apply(baseline,bytes); } catch (const std::runtime_error&) { stale = true; }
    Receiver[1] = 0;
    Require(stale && Calls == 0);
    apply.RequireReady(bytes);
    Require(source.Capture() == baseline && Calls == 0);
    application.Apply(baseline,bytes);
    Require(Calls == 1 && Receiver == std::array<std::int32_t, 4>{17,23,41,0});
    Require(source.Capture() == bytes && source.Layout.Read(baseline, 0) == 0 && source.Layout.Read(baseline, 1) == 0);
    application.Verify(bytes,selectedValues,3);
    Mirrors[1] = 0;
    application.Verify(bytes,selectedValues,1);
    bool mirrorMismatch = false;
    try { application.Verify(bytes,selectedValues,3); } catch (const std::runtime_error&) { mirrorMismatch = true; }
    Mirrors[1] = 41;
    Require(mirrorMismatch && Calls == 1);
    Receiver[0] = 18;
    application.Verify(bytes,selectedValues,3);
    Receiver[0] = 17;
    Receiver[1] = 24;
    bool payloadMismatch = false;
    try { application.Verify(bytes,selectedValues,3); } catch (const std::runtime_error&) { payloadMismatch = true; }
    Receiver[1] = 23;
    Require(payloadMismatch && Calls == 1);
    Control = 1;
    bool lostControl = false;
    try { application.Verify(bytes,selectedValues,3); } catch (const std::runtime_error&) { lostControl = true; }
    Control = 0;
    Require(lostControl);
    application.Verify(bytes,selectedValues,3);
    for (std::size_t size : {std::size_t{0},std::size_t{7},std::size_t{9}}) {
        const std::vector<std::byte> invalid(size);
        bool rejected = false;
        try { apply.RequireReady(invalid); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected && Calls == 1);
        rejected = false;
        try { apply.Apply(invalid); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected && Calls == 1);
    }
    bool foreignRejected = false;
    std::thread foreign([&] {
        try { apply.Apply(bytes); } catch (const std::logic_error&) { foreignRejected = true; }
    });
    foreign.join();
    Require(foreignRejected && Calls == 1);
    EngineThreadFixture::Initialized = 0;
    bool uninitialized = false;
    try { apply.Apply(bytes); } catch (const std::runtime_error&) { uninitialized = true; }
    EngineThreadFixture::Initialized = 1;
    Require(uninitialized && Calls == 1);
    for (bool badCode : {false, true}) {
        const auto invalid = X86NoSavePayloadApply::Parse(Descriptor(badCode, !badCode), EngineThreadFixture::Binding());
        bool rejected = false;
        try { invalid.RequireReady(bytes); } catch (const std::runtime_error&) { rejected = true; }
        Require(rejected && Calls == 1);
        rejected = false;
        try { invalid.Apply(bytes); } catch (const std::runtime_error&) { rejected = true; }
        Require(rejected && Calls == 1);
    }
    const auto readonlyApply = X86NoSavePayloadApply::Parse(
        Descriptor(false, false, reinterpret_cast<std::uintptr_t>(ReadonlyReceiver.data())), EngineThreadFixture::Binding());
    bool readonlyRejected = false;
    try { readonlyApply.Apply(bytes); } catch (const std::runtime_error&) { readonlyRejected = true; }
    Require(readonlyRejected && Calls == 1);
    LoseThread = true;
    bool changedThreadRejected = false;
    try { apply.Apply(bytes); } catch (const std::runtime_error&) { changedThreadRejected = true; }
    LoseThread = false;
    EngineThreadFixture::Initialized = 1;
    Require(changedThreadRejected && Calls == 2);
    for (int mode : {0,1,2}) {
        Receiver[1] = 0; Receiver[2] = 0; Mirrors = {0,0};
        const int beforeCalls = Calls;
        helen::script::tests::PayloadApplicationTransactionFixture transaction(application,source.Capture(),bytes,Mirrors[1],mode == 2);
        helen::script::VerifiedOwnerOperation operation(transaction);
        const helen::script::NativeEventPacket request(31,1,1,selectedValues);
        Control = mode == 1 ? 1 : 0;
        bool failed = false;
        try { operation.Execute(request,selectedValues); } catch (const std::runtime_error&) { failed = true; }
        Require(failed == (mode != 0) && operation.IsLocked() == (mode == 2) && transaction.Published == (mode == 0));
        Require(transaction.Stages == (mode == 1 ? 0u : 1u) && Calls == beforeCalls + (mode == 1 ? 0 : 1));
        if (mode == 2) {
            bool refused = false;
            try { operation.Execute(request,selectedValues); } catch (const std::logic_error&) { refused = true; }
            Require(refused && Calls == beforeCalls+1 && transaction.Stages == 1 && !transaction.Published);
        }
        Control = 0;
    }
#else
    bool rejected = false;
    try { (void)X86NoSavePayloadApply::Parse(Descriptor(), EngineThreadFixture::Binding()); }
    catch (const std::runtime_error&) { rejected = true; }
    Require(rejected && Calls == 0);
#endif
}
/** @brief Parses an explicit pack descriptor without invoking its foreign game entry or resolving its receiver. */
void Candidate(const char* path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    Require(static_cast<bool>(file));
    const std::streamoff size = file.tellg();
    Require(size > 0 && size <= 8192);
    std::string bytes(static_cast<std::size_t>(size), '\0');
    file.seekg(0);
    Require(static_cast<bool>(file.read(bytes.data(), static_cast<std::streamsize>(size))));
    (void)helen::script::X86NoSavePayloadApply::Parse(bytes, helen::script::EngineThreadFixture::Binding());
    std::cout << "NO_SAVE_APPLY_CANDIDATE_PARSE_PASS\n";
}
}
/** @brief Executes no game code and disables crash dialogs only for this fixture. */
int main(int argc, char** argv) {
    SetErrorMode(0x8003);
    try {
        Require(argc == 1 || argc == 2);
        Run();
        if (argc == 2) { Candidate(argv[1]); }
        std::cout << "X86_NO_SAVE_PAYLOAD_APPLY_PASS\n";
        return 0;
    }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
