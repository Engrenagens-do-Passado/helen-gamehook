#pragma once

namespace helen::script {
/** @brief Explicit nonwaiting submission outcomes; only Accepted produces a native ticket. */
enum class NativeSubmitStatus {
    /** @brief Copied into bounded native storage; later close/context revocation can still cancel it. */
    Accepted = 0,
    /** @brief All outstanding capacity is occupied; caller must retain its unapplied UI state. */
    Busy = 1,
    /** @brief The mailbox lifetime is permanently revoked. */
    Closed = 2,
    /** @brief Only the registered game-side producer may submit. */
    WrongThread = 3,
    /** @brief Event identity, count or finite-number requirements were violated. */
    Invalid = 4
};
}
