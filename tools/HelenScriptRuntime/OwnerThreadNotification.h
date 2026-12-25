#pragma once

namespace helen::script {
/** @brief Native-only wake-up contract; implementations signal the established owner without executing engine work on the submitting thread. */
class OwnerThreadNotification {
public:
    /** @brief Implementations remain alive until the submitting thread has joined and the handoff has closed. */
    virtual ~OwnerThreadNotification() = default;
    /** @brief Announces already published work without carrying requests, script values, or mutable authority. */
    virtual void Notify() const = 0;
};
}
