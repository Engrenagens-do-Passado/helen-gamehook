#pragma once
#include "AppContainerProfile.h"
#include "WorkerProcess.h"
#include <filesystem>
#include <memory>
#include "ScopedFileGrant.h"
namespace helen::sandbox {
    /** @brief Builds a suspended LPAC worker without inherited handles or fallback launch modes. */
    class RestrictedWorkerLauncher {
    private:
        /** @brief Required identity whose lifetime must exceed every launched worker. */
        AppContainerProfile& Profile;
        /** @brief Optional until the first launch; retains the image grant until all children exit. */
        std::unique_ptr<ScopedFileGrant> ImageGrant;
    public:
        /** @brief Binds the explicitly owned profile; does not create a process. */
        explicit RestrictedWorkerLauncher(AppContainerProfile& profile);
        /** @brief Launches a validated executable; only the pipe name is passed as a nonsecret argument. */
        WorkerProcess Launch(const std::filesystem::path& image, const std::wstring& pipeName);
        /** @brief Restores the sole image grant after launched processes have exited. */
        void Close();
    };
}
