#pragma once
#include <windows.h>
#include <filesystem>
#include <string>
namespace helen::script { class PinnedWorkerImage; }
namespace helen::sandbox::tests {
    /** @brief Exercises network refusal through the production prepared launcher with a native hostile fixture, not the live interpreter or its IPC protocol. */
    class PreparedNetworkTests {
        /** @brief Launches the hash-pinned fixture with a valid live-shaped descriptor, journals its identity before resume, and returns its bounded exit status. */
        static DWORD RunWorker(const script::PinnedWorkerImage& image, PSID container,
            const std::wstring& mode, const std::wstring& target);
    public:
        /** @brief Requires an independently supplied image hash, tests four native endpoint denials and Winsock connect coverage, and checks temporary profile/ACL cleanup. */
        static bool Run(const std::filesystem::path& image, const std::string& approvedHash);
    };
}
