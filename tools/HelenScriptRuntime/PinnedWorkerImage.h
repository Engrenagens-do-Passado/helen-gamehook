#pragma once
#include "NativeHandle.h"
#include <filesystem>
#include <string_view>
#include <vector>

namespace helen::script {
/** @brief Keeps an approved worker's path and bytes immutable from SHA-256 verification through process creation and exit. */
class PinnedWorkerImage final {
private:
    /** @brief Exact normalized local path supplied by trusted host configuration, not by a script. */
    const std::filesystem::path Path;
    /** @brief Root-to-leaf directory handles prevent replacing an ancestor during image verification or launch. */
    std::vector<sandbox::NativeHandle> Directories;
    /** @brief Read-only image handle denies concurrent writes, rename and deletion for this owner's lifetime. */
    sandbox::NativeHandle File;
public:
    /** @brief Requires the caller's independently approved SHA-256 and pins the same file whose bytes are verified. */
    PinnedWorkerImage(const std::filesystem::path& path, std::string_view approvedSha256);
    /** @brief Prevents duplicate ownership of pinned namespace and image identities. */
    PinnedWorkerImage(const PinnedWorkerImage&) = delete;
    /** @brief Prohibits replacing an already approved live image with another pathname. */
    PinnedWorkerImage& operator=(const PinnedWorkerImage&) = delete;
    /** @brief Returns the verified pathname while this object remains alive; callers must not release the pin before process exit. */
    const std::filesystem::path& GetPath() const noexcept;
private:
    /** @brief Pins each ordinary ancestor before opening its child, rejecting relative, network and reparse paths. */
    static std::vector<sandbox::NativeHandle> PinDirectories(const std::filesystem::path& path);
    /** @brief Opens one ordinary single-link file and verifies its approved bytes before transferring handle ownership. */
    static sandbox::NativeHandle OpenApprovedImage(const std::filesystem::path& path, std::string_view approvedSha256);
    /** @brief Streams at most 64 MiB from the retained read-only handle and compares the exact SHA-256 approval. */
    static void VerifyHash(HANDLE file, std::string_view approvedSha256);
};
}
