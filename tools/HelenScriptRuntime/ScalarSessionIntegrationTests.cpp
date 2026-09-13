#include "AppContainerProfile.h"
#include "PreparedScalarHost.h"
#include "ScopedFileGrant.h"
#include "FixtureJournal.h"
#include "LocalCapabilityPipe.h"
#include "ScriptSourceEnvelope.h"
#include "PinnedWorkerImage.h"
#include <HelenHook/RuntimeValueStore.h>
#include <HelenHook/StartupScalarCommit.h>
#include <windows.h>
#include <array>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

/** @brief Runs the supplied compiled Batman handler through LPAC and commits its validated result into real native hook storage. */
int wmain(int count, wchar_t** arguments) {
    SetErrorMode(0x8003);
    helen::RuntimeValueStore store;
    try {
        if (count != 3 && count != 4) { throw std::invalid_argument("Require a compiled handler path, worker approval digest and optional expected rejection"); }
        std::ifstream file(std::filesystem::path(arguments[1]), std::ios::binary);
        std::array<char, 4096> source{};
        if (!file) { throw std::runtime_error("Cannot open compiled handler"); }
        file.read(source.data(), source.size());
        if (file.bad() || !file.eof()) { throw std::runtime_error("Cannot read bounded compiled handler"); }
        const auto envelope = helen::sandbox::ScriptSourceEnvelope::Encode(
            std::string_view(source.data(), static_cast<std::size_t>(file.gcount())));
        std::array<wchar_t, 32768> module{};
        const DWORD length = GetModuleFileNameW(nullptr, module.data(), static_cast<DWORD>(module.size()));
        if (length == 0 || length >= module.size()) { throw std::runtime_error("Test module path unavailable"); }
        const std::filesystem::path workerPath = std::filesystem::path(module.data()).parent_path() / L"HelenSandboxWorker.exe";
        std::string approvedHash;
        for (const wchar_t value : std::wstring(arguments[2])) {
            if (value < 0 || value > 127) { throw std::invalid_argument("Worker approval digest must be ASCII"); }
            approvedHash.push_back(static_cast<char>(value));
        }
        helen::script::PinnedWorkerImage approvedImage(workerPath, approvedHash);
        if (!store.RegisterSlot({"subtitle.scale", "float32", 1.5}) || !store.RegisterSlot({"unrelated", "float32", 7.0})) {
            throw std::runtime_error("Native slot registration failed");
        }
        helen::StartupScalarCommit commit(store, "subtitle.scale", 1.0, 8.0);
        helen::sandbox::AppContainerProfile profile;
        helen::sandbox::ScopedFileGrant preparedPermission(approvedImage.GetPath(), profile.GetSid());
        const double proposal = helen::script::PreparedScalarHost::Evaluate(approvedImage, profile.GetSid(), envelope, 3.0);
        preparedPermission.Close();
        profile.Close();
        commit.Commit(proposal);
        if (store.TryGetDouble("subtitle.scale") != 4.0 || store.TryGetDouble("unrelated") != 7.0) {
            throw std::runtime_error("Validated worker result did not initialize only the subtitle slot");
        }
        std::puts("{\"suite\":\"ScalarSessionIntegration\",\"outcome\":\"Pass\",\"input\":3,\"subtitleScale\":4}");
        return 0;
    } catch (const std::exception& error) {
        if (count == 4) {
            std::string expected;
            for (const wchar_t value : std::wstring(arguments[3])) {
                if (value > 127) { return 2; }
                expected.push_back(static_cast<char>(value));
            }
            if (!expected.empty() && std::string(error.what()).find(expected) != std::string::npos &&
                store.TryGetDouble("subtitle.scale") == 1.5 && store.TryGetDouble("unrelated") == 7.0) {
                std::puts("{\"suite\":\"ScalarSessionRejection\",\"outcome\":\"Pass\",\"slotsUnchanged\":true}");
                return 0;
            }
        }
        std::fprintf(stderr, "SCALAR_INTEGRATION_FAILURE: %s\n", error.what());
        return 1;
    }
}
