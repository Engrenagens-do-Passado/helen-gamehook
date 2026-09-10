#include <windows.h>
#include <array>
#include <cstdio>
#include <filesystem>
#include <stdexcept>
#include "AppContainerProfile.h"
#include "RestrictedWorkerLauncher.h"
#include "LocalCapabilityPipe.h"

/** @brief Runs only the adjacent fixed-script fixture under the existing validated LPAC launcher. */
int main() {
    SetErrorMode(0x8003);
    try {
        std::array<wchar_t, 32768> path{};
        const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        if (length == 0 || length >= path.size()) { throw std::runtime_error("Evaluation image path unavailable"); }
        const std::filesystem::path workerImage = std::filesystem::path(path.data()).parent_path() / L"HelenSandboxWorker.exe";
        helen::sandbox::AppContainerProfile profile;
        helen::sandbox::RestrictedWorkerLauncher launcher(profile);
        {
            helen::sandbox::LocalCapabilityPipe pipe(profile.GetSid());
            helen::sandbox::WorkerProcess worker = launcher.Launch(workerImage,
                L"bridge|" + std::to_wstring(GetCurrentProcessId()) + L"|" + pipe.GetName());
            worker.Resume();
            pipe.Serve(worker, profile.GetSid());
            const DWORD result = worker.Wait(10000);
            if (result != 0) { throw std::runtime_error("Restricted engine fixtures failed: exit " + std::to_string(result)); }
        }
        launcher.Close();
        profile.Close();
        std::puts("{\"case\":\"restricted-engine\",\"outcome\":\"Pass\"}");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "RESTRICTED_ENGINE_FAILURE: %s\n", error.what());
        return 1;
    }
}
