#include "EngineConfigFileBinding.h"
#include <windows.h>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {
/** @brief Maintains fixture assertions in optimized builds. */
void Require(bool condition) {
    if (!condition) { throw std::runtime_error("Config file binding assertion failed"); }
}
/** @brief Tests the real filesystem identity gate using only a newly created explicit fixture directory. */
void Run(const std::filesystem::path& root) {
    using helen::script::EngineConfigFileBinding;
    Require(root.is_absolute() && !std::filesystem::exists(root));
    std::filesystem::create_directories(root / "Config");
    const auto original = root / "Config/Engine.ini";
    const auto other = root / "Config/Other.ini";
    std::ofstream first(original, std::ios::binary);
    first << "[Section]\nValue=3\n";
    first.close();
    Require(!first.fail());
    std::ofstream second(other, std::ios::binary);
    second << "[Section]\nValue=3\n";
    second.close();
    Require(!second.fail());
    const auto binding = EngineConfigFileBinding::Parse(R"({"logicalName":"../Game/Engine.ini","relativePath":"Config/Engine.ini"})");
    binding.Require(L"../Game/Engine.ini", root, original);
    for (const std::wstring& logical : {std::wstring(), std::wstring(L"../Game/Other.ini"), original.wstring()}) {
        bool rejected = false;
        try { binding.Require(logical, root, original); } catch (const std::exception&) { rejected = true; }
        Require(rejected);
    }
    for (const std::filesystem::path& incorrectRoot : {std::filesystem::path(), std::filesystem::path("relative"), root / "wrong"}) {
        bool rejected = false;
        try { binding.Require(L"../Game/Engine.ini", incorrectRoot, original); } catch (const std::exception&) { rejected = true; }
        Require(rejected);
    }
    for (const std::filesystem::path& incorrectOriginal : {other, root / "missing.ini", root / "Config", std::filesystem::path("relative.ini")}) {
        bool rejected = false;
        try { binding.Require(L"../Game/Engine.ini", root, incorrectOriginal); } catch (const std::exception&) { rejected = true; }
        Require(rejected);
    }
    for (const char* relative : {"../Engine.ini", "/Engine.ini", "C:/Engine.ini", "Config/NUL.ini", "Config//Engine.ini", "Config/"}) {
        bool rejected = false;
        try { (void)EngineConfigFileBinding::Parse(std::string("{\"logicalName\":\"key\",\"relativePath\":\"") + relative + "\"}"); }
        catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
    for (const char* invalid : {"{}", R"({"logicalName":"","relativePath":"Config/Engine.ini"})",
        R"({"logicalName":"key","relativePath":"Config/Engine.ini","fallback":true})"}) {
        bool rejected = false;
        try { (void)EngineConfigFileBinding::Parse(invalid); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
}
/** @brief Exercises the actual Batman mapping against fixed owned fixture paths, never paths selected by descriptor content. */
void Candidate(const char* path, const std::filesystem::path& root) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    Require(static_cast<bool>(input));
    const std::streamoff size = input.tellg();
    Require(size > 0 && size <= 4096);
    std::string json(static_cast<std::size_t>(size), '\0');
    input.seekg(0);
    Require(static_cast<bool>(input.read(json.data(), static_cast<std::streamsize>(size))));
    const auto binding = helen::script::EngineConfigFileBinding::Parse(json);
    const auto original = root / "BmGame/Config/BmEngine.ini";
    Require(!std::filesystem::exists(original));
    std::filesystem::create_directories(original.parent_path());
    std::ofstream output(original, std::ios::binary);
    output << "[SystemSettings]\nBloom=True\n";
    output.close();
    Require(!output.fail());
    binding.Require(L"..\\BmGame\\Config\\BmEngine.ini", root, original);
    std::cout << "ENGINE_CONFIG_FILE_CANDIDATE_PASS\n";
}
}
/** @brief Uses only the explicit fresh fixture root; no game files or native engine calls occur. */
int main(int argc, char** argv) {
    SetErrorMode(0x8003);
    try {
        Require(argc == 2 || argc == 3);
        const auto root = std::filesystem::absolute(argv[1]);
        Run(root);
        if (argc == 3) { Candidate(argv[2], root); }
        std::cout << "ENGINE_CONFIG_FILE_BINDING_PASS\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
