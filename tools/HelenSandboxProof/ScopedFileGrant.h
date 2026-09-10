#pragma once
#include <windows.h>
#include <filesystem>
#include "NativeHandle.h"
#include <vector>
namespace helen::sandbox {
    /** @brief Temporarily grants one generated executable read/execute access to a specific container SID. */
    class ScopedFileGrant {
    private:
        /** @brief Exact fixture image path; no directory ACL is changed. */
        std::filesystem::path Path;
        /** @brief Root-to-leaf directory handles prevent namespace replacement while the grant is active. */
        std::vector<NativeHandle> Directories;
        /** @brief The inspected executable remains pinned against content writes, deletion and rename. */
        NativeHandle File;
        /** @brief Original descriptor allocated by GetSecurityInfo for the retained executable handle. */
        PSECURITY_DESCRIPTOR Original;
        /** @brief Preserves the original DACL inheritance protection mode on restoration. */
        SECURITY_INFORMATION Protection;
        /** @brief Tracks restoration so explicit cleanup and destructor do not duplicate writes. */
        bool Restored;
    public:
        /** @brief Captures and updates only the image DACL, rejecting reparse points and hardlinks. */
        ScopedFileGrant(const std::filesystem::path& path, PSID sid);
        /** @brief Restores the captured DACL and releases its descriptor. */
        ~ScopedFileGrant();
        /** @brief Prevents duplicate ACL owners. */
        ScopedFileGrant(const ScopedFileGrant&) = delete;
        /** @brief Restores original access with observable failure. */
        void Close();
    };
}
