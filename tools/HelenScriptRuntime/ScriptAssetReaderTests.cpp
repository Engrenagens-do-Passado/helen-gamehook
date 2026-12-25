#include "ScriptAssetReader.h"
#include <windows.h>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {
/** @brief Verifies the shared native asset reader against real file identities and sharing modes. */
class ScriptAssetReaderTests final {
public:
    /** @brief Requires refusal without treating a successful empty read as an error result. */
    static void Reject(const std::filesystem::path& path, unsigned long budget) {
        bool rejected = false;
        try { (void)helen::script::ScriptAssetReader::Read(path, budget); }
        catch (const std::exception&) { rejected = true; }
        if (!rejected) { throw std::runtime_error("Unsafe script asset accepted"); }
    }
    /** @brief Checks exact bounds, ordinary single-link identity and refusal while a writer owns the file. */
    static void Run(const std::filesystem::path& root) {
        const auto path = root / "handler.js";
        std::ofstream(path, std::ios::binary) << "1234";
        if (helen::script::ScriptAssetReader::Read(path, 4) != "1234") { throw std::runtime_error("Asset snapshot bytes changed"); }
        Reject(path, 3);
        Reject(path, 0);
        Reject(root / "missing.js", 4);
        Reject("relative.js", 4);
        const auto empty = root / "empty.js";
        std::ofstream(empty, std::ios::binary).close();
        Reject(empty, 4);
        if (!helen::script::ScriptAssetReader::ReadConfiguration(empty).empty()) { throw std::runtime_error("Empty configuration was not preserved"); }
        Reject(path, 65537);
        const auto configuration = root / "settings.ini";
        const std::string large(70000, 'a');
        std::ofstream(configuration, std::ios::binary) << large;
        if (helen::script::ScriptAssetReader::ReadConfiguration(configuration) != large) { throw std::runtime_error("Configuration reader retained script-only size limits"); }
        const std::string maximumConfiguration(16 * 1024 * 1024, 'b');
        std::ofstream(configuration, std::ios::binary | std::ios::trunc) << maximumConfiguration;
        if (helen::script::ScriptAssetReader::ReadConfiguration(configuration) != maximumConfiguration) {
            throw std::runtime_error("Configuration exact byte limit was rejected");
        }
        std::ofstream(configuration, std::ios::binary | std::ios::app) << 'c';
        bool oversizedRejected = false;
        try { (void)helen::script::ScriptAssetReader::ReadConfiguration(configuration); }
        catch (const std::invalid_argument&) { oversizedRejected = true; }
        if (!oversizedRejected) { throw std::runtime_error("Configuration byte limit was exceeded"); }
        const auto alias = root / "alias.js";
        if (!CreateHardLinkW(alias.c_str(), path.c_str(), nullptr)) { throw std::runtime_error("Hardlink fixture setup failed"); }
        Reject(path, 4);
        Reject(alias, 4);
        if (!DeleteFileW(alias.c_str())) { throw std::runtime_error("Hardlink fixture cleanup failed"); }
        HANDLE writer = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (writer == INVALID_HANDLE_VALUE) { throw std::runtime_error("Writer fixture setup failed"); }
        try { Reject(path, 4); }
        catch (...) { CloseHandle(writer); throw; }
        if (!CloseHandle(writer) || helen::script::ScriptAssetReader::Read(path, 4) != "1234") {
            throw std::runtime_error("Asset did not recover after writer release");
        }
    }
};
}
/** @brief Uses a fresh directory and console-only native failure reporting. */
int wmain(int argc, wchar_t** argv) {
    SetErrorMode(0x8003);
    try {
        if (argc != 2 || !std::filesystem::create_directory(argv[1])) { throw std::invalid_argument("Supply a fresh fixture directory"); }
        ScriptAssetReaderTests::Run(std::filesystem::absolute(argv[1]));
        std::cout << "SCRIPT_ASSET_READER_PASS\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
