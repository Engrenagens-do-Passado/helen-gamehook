#pragma once
#include "NativeFileHandle.h"
#include <filesystem>
#include <memory>
#include <string>

namespace helen::script {
/** @brief Durable native recovery evidence held against replacement until completion; records are never interpreted as automatic restore authority. */
class PersistentRecoveryRecord final {
private:
    /** @brief Escaped immutable path/hash fields shared by prepared and committed records. */
    const std::string Evidence;
    /** @brief Native-owned read/write/delete handle prevents marker replacement while this operation is alive. */
    NativeFileHandle File;
    /** @brief Establishes ownership only after CREATE_NEW succeeds; byte publication is a separate initialization step. */
    PersistentRecoveryRecord(std::string evidence, NativeFileHandle file);
public:
    /** @brief Closes the marker without deleting it on abandonment, so recovery evidence survives normal teardown and process exit. */
    ~PersistentRecoveryRecord() noexcept = default;
    /** @brief Prevents duplicating ownership of the retained marker handle. */
    PersistentRecoveryRecord(const PersistentRecoveryRecord&) = delete;
    /** @brief Prevents replacing outstanding recovery evidence. */
    PersistentRecoveryRecord& operator=(const PersistentRecoveryRecord&) = delete;
    /** @brief Creates and flushes a prepared record only after verifying/flushing the exact backup baseline; existing markers are never overwritten. */
    static std::unique_ptr<PersistentRecoveryRecord> Create(const std::filesystem::path& original,
        const std::filesystem::path& backup, const std::string& baseline, const std::string& proposed);
    /** @brief Deterministic native marker path; callers must already own approval for the original. */
    static std::filesystem::path PathForOriginal(const std::filesystem::path& original);
    /** @brief Refuses any existing or inaccessible recovery marker without parsing it or following paths from its contents. */
    static void RequireAbsent(const std::filesystem::path& original);
    /** @brief Durably records verified dependent-state completion before cleanup; failure preserves baseline evidence and blocks future writes. */
    void MarkCommitted();
    /** @brief Removes only this retained marker handle after checked completion or clean pre-write cancellation. */
    void Remove();
private:
    /** @brief Encodes native UTF-16 path code units as JSON escapes, including control characters and surrogate pairs. */
    static std::string EncodePath(const std::filesystem::path& path);
    /** @brief Computes uppercase SHA-256 of bounded exact bytes with the Windows cryptographic provider. */
    static std::string Hash(const std::string& bytes);
    /** @brief Flushes the verified backup through an exclusive ordinary single-link handle before the durable marker can authorize mutation. */
    static void VerifyBackup(const std::filesystem::path& backup, const std::string& baseline);
    /** @brief Rewrites and flushes one fixed native phase, then verifies exact record bytes through the owned handle. */
    void WritePhase(const char* phase);
};
}
