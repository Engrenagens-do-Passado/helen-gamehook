#pragma once

namespace helen::script {
/** @brief Native-owned supervisor lifecycle, readable without a worker round trip. */
enum class LiveSupervisorState {
    /** @brief No thread or worker has started. */
    Created,
    /** @brief Pre-publication initialization is underway. */
    Starting,
    /** @brief Worker is initialized and the event loop accepts queued work. */
    Ready,
    /** @brief Explicit stop joined an orderly worker shutdown. */
    Stopped,
    /** @brief Terminal failure revoked the mailbox; no worker restart or fallback occurs. */
    Failed
};
}
