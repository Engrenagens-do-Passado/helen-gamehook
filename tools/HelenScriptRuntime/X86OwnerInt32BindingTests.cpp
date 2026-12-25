#include "X86OwnerInt32Binding.h"
#include "EngineThreadFixture.h"
#include "OwnerInt32TransactionFixture.h"
#include "VerifiedOwnerOperation.h"
#include <array>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <fstream>
#include <thread>
#include <limits>

namespace {
/** @brief Owned object contains a preserved header and the tested integer field. */
std::array<std::int32_t,2> Object{99,1};
/** @brief Second valid owner distinguishes stale object identity from stale values. */
std::array<std::int32_t,2> Other{99,1};
/** @brief Read-only image object can be observed but must never become a mutation target. */
const std::array<std::int32_t,2> Readonly{77,1};
/** @brief Main-image slot models the required engine object without using game memory. */
void* Owner = Object.data();
/** @brief Code evidence is inspected but never invoked by the field binding. */
__declspec(noinline) int Evidence() { return Object[1]; }
/** @brief Keeps checks active in optimized builds. */
void Require(bool value) { if (!value) { throw std::runtime_error("Owner integer fixture failed"); } }
/** @brief Builds a native declaration for owned memory and existing exact code bytes. */
std::string Descriptor() {
    const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    const auto code = reinterpret_cast<std::uintptr_t>(&Evidence);
    std::array<unsigned char,8> bytes;
    std::memcpy(bytes.data(), reinterpret_cast<const void*>(code), bytes.size());
    std::string hex;
    for (unsigned char value : bytes) { hex += "0123456789ABCDEF"[value >> 4]; hex += "0123456789ABCDEF"[value & 15]; }
    return "{\"owner\":{\"rva\":" + std::to_string(reinterpret_cast<std::uintptr_t>(&Owner)-base) +
        "},\"evidence\":{\"rva\":" + std::to_string(code-base) + ",\"expectedBytes\":\"" + hex +
        "\"},\"offset\":4,\"minimum\":0,\"maximum\":2}";
}
/** @brief Tests actual conditional native writes and stale snapshot refusal. */
void Run() {
    using namespace helen::script;
    EngineThreadFixture::ThreadId = GetCurrentThreadId();
#if defined(_M_IX86)
    EngineThreadFixture::Initialized = 0;
    const auto binding = X86OwnerInt32Binding::Parse(Descriptor(), EngineThreadFixture::Binding());
    bool earlyCapture = false;
    try { (void)binding.Capture(); } catch (const std::runtime_error&) { earlyCapture = true; }
    EngineThreadFixture::Initialized = 1;
    Require(earlyCapture);
    const auto baseline = binding.Capture();
    Require(baseline.Value == 1 && Object[0] == 99);
    binding.RequireReady(baseline,2);
    Require(Object[1] == 1 && Object[0] == 99);
    binding.Apply(baseline,2);
    binding.Verify(baseline,2);
    Require(Object[1] == 2 && binding.Capture().Value == 2 && Object[0] == 99);
    bool stale = false;
    try { binding.Apply(baseline,0); } catch (const std::runtime_error&) { stale = true; }
    Require(stale && Object[1] == 2);
    bool stalePreflight = false;
    try { binding.RequireReady(baseline,0); } catch (const std::runtime_error&) { stalePreflight = true; }
    Require(stalePreflight && Object[1] == 2);
    const auto current = binding.Capture();
    bool wrongReadback = false;
    try { binding.Verify(baseline,1); } catch (const std::runtime_error&) { wrongReadback = true; }
    Require(wrongReadback && Object[1] == 2);
    Owner = Other.data();
    Other[1] = 2;
    bool replacedReadback = false;
    try { binding.Verify(baseline,2); } catch (const std::runtime_error&) { replacedReadback = true; }
    Require(replacedReadback && Other[1] == 2);
    Other[1] = 1;
    bool replacedPreflight = false;
    try { binding.RequireReady(current,0); } catch (const std::runtime_error&) { replacedPreflight = true; }
    Require(replacedPreflight && Other[1] == 1);
    bool replaced = false;
    try { binding.Apply(current,0); } catch (const std::runtime_error&) { replaced = true; }
    Require(replaced && Other[1] == 1);
    Owner = Object.data();
    const auto foreign = X86OwnerInt32Binding::Parse(Descriptor(), EngineThreadFixture::Binding());
    bool wrongBinding = false;
    try { foreign.Apply(current,0); } catch (const std::invalid_argument&) { wrongBinding = true; }
    Require(wrongBinding && Object[1] == 2);
    for (double invalid : {-1.0,3.0,0.5,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()}) {
        bool rejected = false;
        try { binding.Apply(current,invalid); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected && Object[1] == 2);
    }
    EngineThreadFixture::Initialized = 0;
    bool early = false;
    try { binding.Apply(current,0); } catch (const std::runtime_error&) { early = true; }
    EngineThreadFixture::Initialized = 1;
    Require(early && Object[1] == 2);
    bool foreignThread = false;
    std::thread otherThread([&] {
        try { binding.Apply(current,0); } catch (const std::exception&) { foreignThread = true; }
    });
    otherThread.join();
    Require(foreignThread && Object[1] == 2);
    Owner = const_cast<std::int32_t*>(Readonly.data());
    const auto readOnly = binding.Capture();
    bool readonlyPreflight = false;
    try { binding.RequireReady(readOnly,2); } catch (const std::runtime_error&) { readonlyPreflight = true; }
    Require(readonlyPreflight && Readonly[1] == 1);
    bool readonlyRejected = false;
    try { binding.Apply(readOnly,2); } catch (const std::runtime_error&) { readonlyRejected = true; }
    Require(readonlyRejected && Readonly[1] == 1);
    Owner = Object.data();
    std::vector<std::string> invalidDeclarations{"{}","null",std::string(8193,' ')};
    for (const std::string& value : {std::string("3"),std::string("65536"),std::string("1.5")}) {
        std::string descriptor = Descriptor();
        descriptor.replace(descriptor.find("\"offset\":4"),10,"\"offset\":" + value);
        invalidDeclarations.push_back(descriptor);
    }
    for (const std::string& descriptor : invalidDeclarations) {
        bool rejected = false;
        try { (void)X86OwnerInt32Binding::Parse(descriptor,EngineThreadFixture::Binding()); }
        catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
    for (int mode : {0,1,2,3}) {
        Object[1] = 1;
        tests::OwnerInt32TransactionFixture transaction(binding,Object[1],mode);
        VerifiedOwnerOperation operation(transaction);
        const NativeEventPacket request(31,1,1,std::array<double,1>{1});
        if (mode == 1) { Object[1] = 0; }
        bool rejected = false;
        try { operation.Execute(request,std::array<double,1>{2}); }
        catch (const std::runtime_error&) { rejected = true; }
        Require(rejected == (mode != 0) && transaction.Published == (mode == 0));
        Require(operation.IsLocked() == (mode >= 2));
        Require(transaction.Stages == (mode == 1 ? 0u : 1u));
        Require(Object[0] == 99 && Object[1] == (mode == 0 ? 2 : 0));
        if (mode >= 2) {
            bool locked = false;
            try { operation.Execute(request,std::array<double,1>{2}); }
            catch (const std::logic_error&) { locked = true; }
            Require(locked && transaction.Stages == 1 && !transaction.Published && Object[1] == 0);
        }
    }
#else
    bool rejected = false;
    try { (void)X86OwnerInt32Binding::Parse(Descriptor(), EngineThreadFixture::Binding()); }
    catch (const std::runtime_error&) { rejected = true; }
    Require(rejected && Object[1] == 1);
#endif
}
/** @brief Parses one explicit pack declaration without resolving or writing any foreign game addresses. */
void Candidate(const char* path) {
    std::ifstream file(path,std::ios::binary | std::ios::ate);
    Require(static_cast<bool>(file));
    const auto size = file.tellg();
    Require(size > 0 && size <= 8192);
    std::string source(static_cast<std::size_t>(size),'\0');
    file.seekg(0);
    Require(static_cast<bool>(file.read(source.data(),static_cast<std::streamsize>(size))));
    (void)helen::script::X86OwnerInt32Binding::Parse(source,helen::script::EngineThreadFixture::Binding());
    std::cout << "OWNER_INT32_CANDIDATE_PARSE_PASS\n";
}
}
/** @brief Uses only owned native memory and process-local crash-dialog suppression. */
int main(int argc, char** argv) {
    SetErrorMode(0x8003);
    try {
        Require(argc == 1 || argc == 2);
        Run();
        if (argc == 2) { Candidate(argv[1]); }
        std::cout << "X86_OWNER_INT32_BINDING_PASS\n";
        return 0;
    }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
