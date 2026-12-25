#pragma once
namespace helen::script {
/** @brief Outcome of a native-only handoff, independent of any game-specific interpretation of applied settings. */
enum class OwnerThreadOutcome {
    /** @brief The selected native operation returned successfully after its own validation and verification. */
    Applied,
    /** @brief Work was revoked before the native operation was entered; no rollback is implied. */
    Cancelled,
    /** @brief The native operation threw; its original exception is retained for the submitter. */
    Failed,
    /** @brief Native publication violated the transport contract; this is fatal, not an ordinary rejected operation. */
    Faulted
};
}
