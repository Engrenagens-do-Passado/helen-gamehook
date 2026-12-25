#include "MainImagePayloadBinding.h"
#include "EngineThreadFixture.h"
#include <array>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <fstream>

namespace {
/** @brief Owned ordinary image data contains both declared fields and unrelated bytes. */
std::array<std::int32_t, 4> Data{17, 23, 41, 59};
/** @brief Compiled code is never an approved payload data source. */
__declspec(noinline) int Code() { return 71; }
/** @brief Keeps capture and refusal assertions enabled in optimized fixture builds. */
void Require(bool condition) {
    if (!condition) { throw std::runtime_error("Main-image payload assertion failed"); }
}
/** @brief Returns the actual fixture layout with one writable and one read-only field. */
helen::script::Int32PayloadLayout Layout() {
    return helen::script::Int32PayloadLayout::Parse(R"({"byteSize":16,"fields":[
        {"id":0,"offset":4,"writable":true},{"id":1,"offset":8,"writable":false}]})");
}
/** @brief Describes an owned image address through the production payload source parser. */
helen::script::MainImagePayloadBinding Binding(std::uintptr_t address) {
    return helen::script::MainImagePayloadBinding::Parse("{\"rva\":" +
        std::to_string(address - reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))) + "}",
        Layout(), helen::script::EngineThreadFixture::Binding());
}
/** @brief Captures real data and checks that copied edits never modify the source. */
void Run() {
    using helen::script::EngineThreadFixture;
    EngineThreadFixture::ThreadId = GetCurrentThreadId();
    const auto binding = Binding(reinterpret_cast<std::uintptr_t>(Data.data()));
    const auto captured = binding.Capture();
    Require(captured.size() == sizeof(Data) && std::memcmp(captured.data(), Data.data(), sizeof(Data)) == 0);
    Require(binding.Layout.Read(captured, 0) == 23 && binding.Layout.Read(captured, 1) == 41);
    const std::array<helen::script::Int32PayloadEdit, 1> edits{helen::script::Int32PayloadEdit(0, 29)};
    const auto changed = binding.Layout.Build(captured, edits);
    const std::array<std::int32_t, 4> expected{17, 29, 41, 59};
    Require(std::memcmp(changed.data(), expected.data(), sizeof(expected)) == 0 && Data[1] == 23);
    Data[1] = 31;
    Require(binding.Layout.Read(captured, 0) == 23 && binding.Layout.Read(binding.Capture(), 0) == 31);
    Data[1] = 23;
    EngineThreadFixture::Initialized = 0;
    bool uninitialized = false;
    try { (void)binding.Capture(); } catch (const std::runtime_error&) { uninitialized = true; }
    EngineThreadFixture::Initialized = 1;
    Require(uninitialized);
    bool foreign = false;
    std::thread other([&] {
        try { (void)binding.Capture(); } catch (const std::runtime_error&) { foreign = true; }
    });
    other.join();
    Require(foreign);
    const auto code = Binding(reinterpret_cast<std::uintptr_t>(&Code));
    bool codeRejected = false;
    try { (void)code.Capture(); } catch (const std::runtime_error&) { codeRejected = true; }
    Require(codeRejected);
    const auto outside = helen::script::MainImagePayloadBinding::Parse(R"({"rva":4294967295})", Layout(), EngineThreadFixture::Binding());
    bool outsideRejected = false;
    try { (void)outside.Capture(); } catch (const std::runtime_error&) { outsideRejected = true; }
    Require(outsideRejected);
    for (const std::string& invalid : {std::string("{}"), std::string("null"), std::string(R"({"rva":0})"),
        std::string(R"({"rva":1.5})"), std::string(R"({"rva":4294967296})"), std::string(R"({"rva":1,"size":16})"),
        std::string(4097, ' ')}) {
        bool rejected = false;
        try { (void)helen::script::MainImagePayloadBinding::Parse(invalid, Layout(), EngineThreadFixture::Binding()); }
        catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
}
/** @brief Reads only an explicitly supplied bounded native test artifact. */
std::string ReadDocument(const char* path, std::streamoff maximum) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    Require(static_cast<bool>(file));
    const std::streamoff size = file.tellg();
    Require(size > 0 && size <= maximum);
    std::string bytes(static_cast<std::size_t>(size), '\0');
    file.seekg(0);
    Require(static_cast<bool>(file.read(bytes.data(), static_cast<std::streamsize>(size))));
    return bytes;
}
/** @brief Parses real source/layout artifacts without reading their game memory addresses in the fixture process. */
void Candidate(const char* source, const char* layout) {
    const auto binding = helen::script::MainImagePayloadBinding::Parse(ReadDocument(source, 4096),
        helen::script::Int32PayloadLayout::Parse(ReadDocument(layout, 32768)), helen::script::EngineThreadFixture::Binding());
    Require(binding.Layout.ByteSize == 684);
    std::cout << "PAYLOAD_SOURCE_CANDIDATE_PARSE_PASS\n";
}
}
/** @brief Runs owned data capture only with process-local crash dialogs disabled. */
int main(int argc, char** argv) {
    SetErrorMode(0x8003);
    try {
        Require(argc == 1 || argc == 3);
        Run();
        if (argc == 3) { Candidate(argv[1], argv[2]); }
        std::cout << "MAIN_IMAGE_PAYLOAD_PASS\n";
        return 0;
    }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
