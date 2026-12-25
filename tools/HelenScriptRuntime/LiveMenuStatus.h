#pragma once

namespace helen::script {
/** @brief Numeric menu operation state, owned by the native producer rather than a script-supplied result. */
enum class LiveMenuStatus {
    /** @brief No menu operation has been accepted in this session. */
    Idle = 0,
    /** @brief One menu operation owns the completion channel until consumed or revoked. */
    Pending = 1,
    /** @brief The native target applied and its correlated completion was consumed. */
    Applied = 2,
    /** @brief Explicit generation cancellation revoked completion delivery, not earlier mutations. */
    Cancelled = 3,
    /** @brief The session is not ready or has stopped normally. */
    Unavailable = 4,
    /** @brief Terminal worker/native failure revoked further submissions for this lifetime. */
    Failed = 5,
    /** @brief Native preflight rejected the last menu request; worker and unrelated events remain available. */
    Rejected = 6,
    /** @brief The last menu operation has uncertain mutation integrity and remains locked for its native lifetime. */
    Locked = 7
};
}
