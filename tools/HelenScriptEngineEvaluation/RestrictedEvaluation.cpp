#include <windows.h>
#include <array>
#include <cstdio>
#include <filesystem>
#include <stdexcept>
#include <string_view>
#include <system_error>
#include "AppContainerProfile.h"
#include "RestrictedWorkerLauncher.h"
#include "LocalCapabilityPipe.h"
#include "ScriptSourceEnvelope.h"
#include "SuppliedScriptSource.h"
#include "ScriptCompletionCodec.h"

/** @brief Runs only the adjacent fixed-script fixture under the existing validated LPAC launcher. */
int main(int argc, char** argv) {
    SetErrorMode(0x8003);
    try {
        const bool rejectSource = argc == 2 && std::string_view(argv[1]) == "--invalid-source";
        const bool suppliedSource = argc == 3 && std::string_view(argv[1]) == "--source-base64";
        if (argc != 1 && !rejectSource && !suppliedSource) { throw std::invalid_argument("Unknown restricted fixture mode"); }
        auto source = suppliedSource ? helen::sandbox::SuppliedScriptSource::Decode(argv[2]) : helen::sandbox::ScriptSourceEnvelope::Encode(
            "let argumentRejected=false; try { helen.readSnapshot('not-a-capability'); } catch { argumentRejected=true; }"
            "const snapshot=helen.readSnapshot();"
            "let repeatRejected=false; try { helen.readSnapshot(); } catch (error) { repeatRejected=error.message==='Capability request failed'; }"
            "argumentRejected && repeatRejected ? snapshot : -1;");
        if (rejectSource) { source[0] = std::byte{0}; }
        std::array<wchar_t, 32768> path{};
        const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        if (length == 0 || length >= path.size()) { throw std::runtime_error("Evaluation image path unavailable"); }
        const std::filesystem::path workerImage = std::filesystem::path(path.data()).parent_path() / L"HelenSandboxWorker.exe";
        helen::sandbox::AppContainerProfile profile;
        helen::sandbox::RestrictedWorkerLauncher launcher(profile);
        {
            helen::sandbox::LocalCapabilityPipe pipe(profile.GetSid());
            helen::sandbox::WorkerProcess worker = launcher.Launch(workerImage,
                L"source|" + std::to_wstring(GetCurrentProcessId()) + L"|" + pipe.GetName());
            worker.Resume();
            bool sourceClosed = false;
            std::string diagnostic;
            try { diagnostic = pipe.ServeSource(worker, profile.GetSid(), source); }
            catch (const std::system_error& error) {
                const int code = error.code().value();
                if (!rejectSource || (code != ERROR_BROKEN_PIPE && code != ERROR_PIPE_NOT_CONNECTED && code != ERROR_NO_DATA)) {
                    DWORD workerStatus = 0;
                    if (GetExitCodeProcess(worker.ProcessHandle(), &workerStatus)) { std::fprintf(stderr, "SOURCE_WORKER_EXIT: %lu\n", workerStatus); }
                    throw;
                }
                sourceClosed = true;
            }
            if (!diagnostic.empty()) { std::fprintf(stderr, "%s\n", helen::sandbox::ScriptCompletionCodec::LogRecord(diagnostic).c_str()); }
            const DWORD result = worker.Wait(10000);
            if (rejectSource) {
                if (!sourceClosed || result != 45) { throw std::runtime_error("Malformed source did not fail before capability dispatch"); }
            } else if (!diagnostic.empty()) {
                if (result == 0) { throw std::runtime_error("Worker failure report disagrees with zero exit"); }
                throw std::runtime_error("Restricted script failed: exit " + std::to_string(result));
            } else if (result != 0) { throw std::runtime_error("Restricted engine fixtures failed: exit " + std::to_string(result)); }
        }
        launcher.Close();
        profile.Close();
        std::puts(rejectSource ? "{\"case\":\"source-rejection\",\"outcome\":\"Pass\"}" : "{\"case\":\"restricted-engine\",\"outcome\":\"Pass\"}");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "RESTRICTED_ENGINE_FAILURE: %s\n", error.what());
        return 1;
    }
}
