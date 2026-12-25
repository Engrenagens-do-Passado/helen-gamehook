#pragma once
#include "NativeEventPacket.h"
#include "OwnerThreadOutcome.h"
#include <exception>
#include <utility>
#include <optional>
namespace helen::script {
/** @brief Immutable correlated result retained until the submitting thread consumes the sole outstanding operation. */
class OwnerThreadCompletion final {
public:
    /** @brief Original native request identity and input values, separate from both worker proposal and verified publication. */
    const NativeEventPacket Request;
    /** @brief Distinguishes successful execution, unstarted cancellation and a thrown native failure. */
    const OwnerThreadOutcome Outcome;
    /** @brief Present only when execution threw; preserves the original error without formatting on the owner thread. */
    const std::exception_ptr Failure;
    /** @brief Owned verified result exists only for Applied; cancellation and failure never carry earlier successful values. */
    const std::optional<NativeEventPacket> Publication;
    /** @brief Owner-observed sticky integrity state copied with a failed completion; no supervisor reads the operation directly. */
    const bool MutationLocked;
    /** @brief Copies the retained request and adopts its execution result after synchronized publication. */
    OwnerThreadCompletion(const NativeEventPacket& request, OwnerThreadOutcome outcome, std::exception_ptr failure,
        const std::optional<NativeEventPacket>& publication, bool mutationLocked)
        : Request(request), Outcome(outcome), Failure(std::move(failure)), Publication(publication), MutationLocked(mutationLocked) {}
};
}
