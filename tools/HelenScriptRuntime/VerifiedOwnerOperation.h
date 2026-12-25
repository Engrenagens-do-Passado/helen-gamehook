#pragma once
#include "OwnerThreadOperation.h"
#include "OwnerThreadTransaction.h"
#include <thread>

namespace helen::script {
/** @brief Enforces owner affinity, ordered verification and permanent mutation-failure lock for one native transaction lifetime. */
class VerifiedOwnerOperation final : public OwnerThreadOperation {
private:
    /** @brief Construction thread alone may execute phases or inspect mutable lock state. */
    const std::thread::id Owner;
    /** @brief Required trusted transaction outlives this operation and any queued invocation. */
    OwnerThreadTransaction& Transaction;
    /** @brief Owner-thread reentry guard; never used as a cross-thread synchronization primitive. */
    bool Busy = false;
    /** @brief Sticky uncertainty once any possibly mutating phase throws; no reset is available. */
    bool Locked = false;
public:
    /** @brief Retains native dependencies and captures owner identity without entering the transaction. */
    explicit VerifiedOwnerOperation(OwnerThreadTransaction& transaction);
    /** @brief Prevents copying lock state or creating multiple wrappers for one logical lifetime by copy. */
    VerifiedOwnerOperation(const VerifiedOwnerOperation&) = delete;
    /** @brief Prevents replacing an established transaction lifetime. */
    VerifiedOwnerOperation& operator=(const VerifiedOwnerOperation&) = delete;
    /** @brief Runs preflight, stage, apply, verify and publish once; preserves all thrown exceptions and never retries. */
    NativeEventPacket Execute(const NativeEventPacket& request, std::span<const double> proposal) override;
    /** @brief Returns sticky integrity state on the owner thread; foreign-thread observation is rejected. */
    bool IsLocked() const override;
private:
    /** @brief Rejects foreign calls before accessing either mutable flags or borrowed transaction state. */
    void RequireOwner() const;
};
}
