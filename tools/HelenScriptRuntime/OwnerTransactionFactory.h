#pragma once
#include "ApprovedOwnerTransaction.h"
#include "LiveOwnerGrant.h"

namespace helen { class LoadedBuildPack; }
namespace helen::script {
/** @brief Trusted native construction boundary for independently approved recipe bindings, never exposed to worker code. */
class OwnerTransactionFactory {
public:
    /** @brief Releases construction-only state; returned registrations must independently retain all required dependencies. */
    virtual ~OwnerTransactionFactory() = default;
    /** @brief Builds one matching registration against the prepared source; must validate bindings without executing mutation phases or starting a worker. */
    virtual std::unique_ptr<ApprovedOwnerTransaction> Create(const LoadedBuildPack& pack, const LiveOwnerGrant& grant,
        NativeEventMailbox& mailbox) = 0;
};
}
