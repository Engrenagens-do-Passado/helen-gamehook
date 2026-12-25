#pragma once
#include "PersistentIniSnapshot.h"
#include "PersistentRecoveryRecord.h"
#include <HelenHook/StagedFileCopy.h>
#include <HelenHook/FileWriteRoutingTransaction.h>
#include <memory>

namespace helen::script {
class PersistentIniWriter;
/** @brief Two-phase persistent operation retaining a verified backup until its dependent native publication is confirmed. */
class PersistentIniWrite final {
private:
    friend class PersistentIniWriter;
    /** @brief Required owner receives sticky failure and must outlive this transaction. */
    PersistentIniWriter& Owner;
    /** @brief Existing captured original copied before mutation, retained on any uncertain outcome. */
    std::unique_ptr<StagedFileCopy> Backup;
    /** @brief Flushed original-adjacent record blocks fresh writers until verified settlement or explicit external recovery. */
    std::unique_ptr<PersistentRecoveryRecord> Record;
    /** @brief Optional only before acquisition or after synchronization; a retained unsettled scope latches routes on failure. */
    std::unique_ptr<FileWriteRoutingTransaction> Route;
    /** @brief Verified post-write selection/identity/bytes exist only after successful disk and session settlement. */
    std::optional<PersistentIniSnapshot> Committed;
    /** @brief True immediately before the first native write, including writes that subsequently fail. */
    bool MutationStarted = false;
    /** @brief Set only after checked backup cleanup and explicit dependent-state completion. */
    bool Completed = false;
    /** @brief Establishes ownership only; initialization and all fallible IO happen in Apply. */
    explicit PersistentIniWrite(PersistentIniWriter& owner);
public:
    /** @brief Cancels clean preflight failures, or locks the writer and preserves recovery after attempted mutation. */
    ~PersistentIniWrite() noexcept;
    /** @brief Prevents duplicate settlement/cleanup ownership. */
    PersistentIniWrite(const PersistentIniWrite&) = delete;
    /** @brief Prevents replacing an outstanding operation. */
    PersistentIniWrite& operator=(const PersistentIniWrite&) = delete;
    /** @brief Called only after dependent native state succeeds; checked cleanup failure leaves the operation uncertain. */
    void Complete();
private:
    /** @brief Validates the captured original, stages encoded bytes and backup, writes through a pinned native handle, then selectively synchronizes. */
    void Apply(const PersistentIniSnapshot& snapshot, const std::string& value);
    /** @brief Compares identity/bytes before writing while denying other writes/deletes; flushes and verifies the same handle before closing. */
    void WriteOriginal(const PersistentIniSnapshot& snapshot, const std::string& proposed);
    /** @brief Reads one already-owned regular handle from its start under the fixed native configuration budget. */
    static std::string ReadHandle(HANDLE file);
};
}
