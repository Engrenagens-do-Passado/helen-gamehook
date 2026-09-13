#include <HelenHook/PackRepository.h>
#include <HelenHook/ActivePackSetBuilder.h>
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <cstdio>
#include <stdexcept>
#include <string>

namespace {
/** @brief Exercises script opt-in using the real split-pack loader and multi-pack conflict validator. */
class StartupScriptPackTests final {
public:
    /** @brief Loads the deliverable through production pack selection and rejects legacy writers or missing pack-scoped assets. */
    static void RunBatman(const std::filesystem::path& root) {
        const auto loaded = helen::PackRepository().LoadPackSetForExecutable(root, "ShippingPC-BmGame.exe", 38758728,
            "4DAC1F5E2AC6710B7378FDCE74601F616F4753E3756CB5FDA63C7519CC2EB028", {"batman-aa-script-subtitles"});
        helen::ActivePackSet active;
        std::string failure;
        if (!loaded || !helen::ActivePackSetBuilder().TryBuild(*loaded, active, failure)) {
            throw std::runtime_error("Staged Batman script pack failed actual runtime loading: " + failure);
        }
        if (active.StartupScriptIds != std::vector<std::string>{"batman-aa-subtitle-startup"} ||
            !active.StartupCommandIds.empty() || !active.Commands.empty() || !active.StateObservers.empty() ||
            !active.ExternalBindings.empty() || !active.VirtualFiles.empty() || !active.FileWriteRoutes.empty()) {
            throw std::runtime_error("Staged Batman pack retained legacy writers or lost script startup ownership");
        }
        if (active.RuntimeSlots.size() != 1 || active.RuntimeSlots[0].Id != "subtitle.scale" ||
            active.RuntimeSlots[0].Type != "float32" || active.Hooks.size() != 1 ||
            active.TextureReplacements.size() != 1 || !active.EnableD3d9TextureReplacementHooks) {
            throw std::runtime_error("Staged Batman pack lost its native subtitle slot/hook/texture contract");
        }
        const auto blob = active.Hooks[0].AssetResolver.Resolve(active.Hooks[0].Definition.Blob.AssetPath);
        const auto texture = active.TextureReplacements[0].AssetResolver.Resolve(active.TextureReplacements[0].Definition.ReplacementPath);
        if (!blob || !texture || !std::filesystem::is_regular_file(*blob) || !std::filesystem::is_regular_file(*texture)) {
            throw std::runtime_error("Staged Batman pack cannot resolve its native recipe or font texture");
        }
        std::puts("{\"suite\":\"StagedBatmanStartupPack\",\"outcome\":\"Pass\",\"legacyWriters\":false}");
    }
    /** @brief Writes only fixture manifests under the fresh test directory supplied by the runner. */
    static void Write(const std::filesystem::path& path, const std::string& text) {
        std::ofstream stream(path, std::ios::binary | std::ios::trunc);
        if (!stream || !stream.write(text.data(), static_cast<std::streamsize>(text.size()))) { throw std::runtime_error("Fixture manifest write failed"); }
    }
    /** @brief Serializes the optional script field without changing the rest of the valid minimal fixture. */
    static void Build(const std::filesystem::path& root, const std::string& field) {
        Write(root / "startup-fixture/builds/test/build.json",
            "{\"id\":\"test\",\"executable\":\"fixture.exe\",\"match\":{\"fileSize\":123,\"sha256\":\"" + std::string(64, 'a') + "\"}" + field + "}");
    }
    /** @brief Loads exactly the named fixture, refusing malformed declarations rather than selecting another pack. */
    static std::optional<helen::LoadedBuildPackSet> Load(const std::filesystem::path& root) {
        return helen::PackRepository().LoadPackSetForExecutable(root, "fixture.exe", 123, std::string(64, 'a'), {"startup-fixture"});
    }
    /** @brief Verifies positive opt-in, legacy compatibility, malformed fields and duplicate cross-pack authority requests. */
    static void Run(const std::filesystem::path& root) {
        std::filesystem::create_directories(root / "startup-fixture/builds/test");
        Write(root / "startup-fixture/pack.json", "{\"schemaVersion\":1,\"id\":\"startup-fixture\",\"name\":\"Startup fixture\",\"targets\":[{\"executables\":[\"fixture.exe\"]}],\"builds\":[\"test\"]}");
        Write(root / "startup-fixture/builds/test/hooks.json", "{\"hooks\":[]}");
        Build(root, ",\"startupScripts\":[\"ui.scale\"]");
        const auto loaded = Load(root);
        if (!loaded || loaded->Packs.size() != 1 || loaded->Packs[0].Build.StartupScriptIds != std::vector<std::string>{"ui.scale"}) {
            throw std::runtime_error("Actual pack loader discarded the startup script declaration");
        }
        helen::ActivePackSet active;
        std::string failure;
        if (!helen::ActivePackSetBuilder().TryBuild(*loaded, active, failure) || active.StartupScriptIds != std::vector<std::string>{"ui.scale"} || active.LoadedPacks[0].Pack.Id != "startup-fixture") {
            throw std::runtime_error("Active pack merge discarded script order or ownership");
        }
        helen::LoadedBuildPackSet conflict = *loaded;
        conflict.Packs.push_back(loaded->Packs[0]);
        conflict.Packs[1].Pack.Id = "another-pack";
        if (helen::ActivePackSetBuilder().TryBuild(conflict, active, failure) || failure.find("startup script") == std::string::npos) {
            throw std::runtime_error("Duplicate startup profile across packs was not rejected explicitly");
        }
        for (const std::string field : {",\"startupScripts\":null", ",\"startupScripts\":1", ",\"startupScripts\":[1]", ",\"startupScripts\":[\"\"]", ",\"startupScripts\":[\"../escape\"]", ",\"startupScripts\":[\"same\",\"same\"]"}) {
            Build(root, field);
            if (Load(root)) { throw std::runtime_error("Malformed startup script declaration was accepted"); }
        }
        Build(root, "");
        const auto legacy = Load(root);
        if (!legacy || !legacy->Packs[0].Build.StartupScriptIds.empty()) { throw std::runtime_error("Non-script pack compatibility changed"); }
    }
};
}
/** @brief Runs isolated manifest tests without launching workers or a game. */
int wmain(int count, wchar_t** arguments) {
    SetErrorMode(0x8003);
    try {
        if (count != 2 && count != 3) { throw std::invalid_argument("Require a fresh fixture directory and optional staged Batman packs directory"); }
        StartupScriptPackTests::Run(arguments[1]);
        if (count == 3) { StartupScriptPackTests::RunBatman(arguments[2]); }
        std::puts("{\"suite\":\"StartupScriptPack\",\"outcome\":\"Pass\"}");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "STARTUP_PACK_FAILURE: %s\n", error.what());
        return 1;
    }
}
