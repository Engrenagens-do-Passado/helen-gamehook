#pragma once
#include <HelenHook/FileWriteRoutingService.h>
#include <HelenHook/IniValueEdit.h>
#include <HelenHook/SessionIniSnapshot.h>
#include <span>

namespace helen {
/** @brief Publishes validated named INI edits exclusively to one existing redirected session route, never its original. */
class SessionIniOverlay final {
private:
    /** @brief Hard per-file native read budget; protects captured operations from unbounded file growth and allocation. */
    static constexpr std::size_t MaximumFileBytes = 16 * 1024 * 1024;
    /** @brief Required routing owner provides serialization and stale-byte/handle refusal through publication. */
    FileWriteRoutingService& Routing;
    /** @brief Native-approved original anchor; workers must not select or alter it. */
    const std::filesystem::path Original;
public:
    /** @brief Binds required native route dependencies; callers retain approval and exclusive operation ownership. */
    SessionIniOverlay(FileWriteRoutingService& routing, std::filesystem::path original);
    /** @brief Exposes the immutable native route anchor for filename/root authorization; grants no worker file access. */
    const std::filesystem::path& OriginalPath() const noexcept { return Original; }
    /** @brief Requires exactly one distinct redirected-read/write session copy for the bound original. */
    std::filesystem::path RequirePath() const;
    /** @brief Captures original/session bytes before asynchronous evaluation; returned snapshots must not outlive this publisher. */
    SessionIniSnapshot Capture() const;
    /** @brief Verifies this publisher's original still matches its preflight snapshot after native operations; session edits do not invalidate this check. */
    void VerifyOriginal(const SessionIniSnapshot& snapshot) const;
    /** @brief Validates the complete batch, stages and verifies every edit, then publishes with baseline comparison and readback. */
    void Stage(std::span<const IniValueEdit> edits) const;
    /** @brief Publishes only against this owner's unchanged pre-evaluation snapshot; rejects stale/foreign state before staging. */
    void Stage(std::span<const IniValueEdit> edits, const SessionIniSnapshot& snapshot) const;
    /** @brief Captures at most 16 MiB for native integrity comparisons, rejecting oversized files; not a worker-accessible file API. */
    static std::string ReadBytes(const std::filesystem::path& path);
private:
    /** @brief Requires an existing nonempty, untruncated profile value; never creates missing settings implicitly. */
    static std::wstring ReadValue(const std::filesystem::path& path, const IniValueEdit& edit);
    /** @brief Rejects oversized batches and duplicate case-insensitive profile targets before staging starts. */
    static void ValidateBatch(std::span<const IniValueEdit> edits);
};
}
