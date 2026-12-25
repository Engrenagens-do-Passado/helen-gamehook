#include "X86SingleObjectBinding.h"
#include "EngineThreadFixture.h"
#include <iostream>
#include <stdexcept>
#include <array>
#include <thread>
#include <fstream>

namespace {
/** @brief Owned object storage used solely to prove pointer identity. */
int Object = 17;
/** @brief Alternative object exposes stale-owner readback. */
int Other = 23;
/** @brief Single native pointer element addressed by the declared data slot. */
void* Element = &Object;
/** @brief Main-image array data pointer, not the final object itself. */
void* Data = &Element;
/** @brief Signed main-image count must be exactly one before resolving an element. */
std::int32_t Count = 1;
/** @brief Keeps fixture checks active under optimization. */
void Require(bool condition) { if (!condition) { throw std::runtime_error("Single object binding fixture failed"); } }
/** @brief Describes owned array slots relative to this fixture image. */
std::string Descriptor() {
    const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    return "{\"dataRva\":" + std::to_string(reinterpret_cast<std::uintptr_t>(&Data)-base) +
        ",\"countRva\":" + std::to_string(reinterpret_cast<std::uintptr_t>(&Count)-base) + "}";
}
/** @brief Exercises real indirect object capture and required cardinality without modifying game state. */
void Run() {
    using namespace helen::script;
    EngineThreadFixture::ThreadId = GetCurrentThreadId();
    for (const std::string& invalid : {std::string("{}"),std::string(4097,' '),
        std::string(R"({"dataRva":4,"countRva":4})"),std::string(R"({"dataRva":3,"countRva":8})"),
        std::string(R"({"dataRva":4,"countRva":0})"),std::string(R"({"dataRva":4,"countRva":8,"extra":1})")}) {
        bool rejected = false;
        try { (void)X86SingleObjectBinding::Parse(invalid,EngineThreadFixture::Binding()); }
        catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
#if defined(_M_IX86)
    EngineThreadFixture::Initialized = 0;
    const auto binding = X86SingleObjectBinding::Parse(Descriptor(),EngineThreadFixture::Binding());
    bool early = false;
    try { (void)binding.Capture(); } catch (const std::runtime_error&) { early = true; }
    EngineThreadFixture::Initialized = 1;
    Require(early);
    Require(binding.Capture() == &Object);
    binding.RequireSame(&Object);
    for (std::int32_t invalid : {-1,0,2}) {
        Count = invalid;
        bool rejected = false;
        try { (void)binding.Capture(); } catch (const std::runtime_error&) { rejected = true; }
        Require(rejected);
    }
    Count = 1;
    Element = &Other;
    bool replaced = false;
    try { binding.RequireSame(&Object); } catch (const std::runtime_error&) { replaced = true; }
    Require(replaced && binding.Capture() == &Other);
    for (void* invalid : std::array<void*,2>{nullptr,reinterpret_cast<void*>(1)}) {
        Element = invalid;
        bool rejected = false;
        try { (void)binding.Capture(); } catch (const std::runtime_error&) { rejected = true; }
        Require(rejected);
    }
    Element = &Object;
    bool foreignThread = false;
    std::thread foreign([&] {
        try { (void)binding.Capture(); } catch (const std::exception&) { foreignThread = true; }
    });
    foreign.join();
    Require(foreignThread);
    Data = nullptr;
    bool missingArray = false;
    try { (void)binding.Capture(); } catch (const std::runtime_error&) { missingArray = true; }
    Require(missingArray);
    Data = &Element;
#else
    bool rejected = false;
    try { (void)X86SingleObjectBinding::Parse(Descriptor(),EngineThreadFixture::Binding()); }
    catch (const std::runtime_error&) { rejected = true; }
    Require(rejected);
#endif
}
/** @brief Parses an explicitly selected pack artifact without reading its game addresses. */
void Candidate(const char* path) {
    std::ifstream file(path,std::ios::binary | std::ios::ate);
    Require(static_cast<bool>(file));
    const auto size = file.tellg();
    Require(size > 0 && size <= 4096);
    std::string json(static_cast<std::size_t>(size),'\0');
    file.seekg(0);
    Require(static_cast<bool>(file.read(json.data(),static_cast<std::streamsize>(size))));
    (void)helen::script::X86SingleObjectBinding::Parse(json,helen::script::EngineThreadFixture::Binding());
    std::cout << "SINGLE_OBJECT_CANDIDATE_PARSE_PASS\n";
}
}
/** @brief Runs owned-memory tests with process-local crash-dialog suppression. */
int main(int argc, char** argv) {
    SetErrorMode(0x8003);
    try {
        Require(argc == 1 || argc == 2);
        Run();
        if (argc == 2) { Candidate(argv[1]); }
        std::cout << "X86_SINGLE_OBJECT_BINDING_PASS\n";
        return 0;
    }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
