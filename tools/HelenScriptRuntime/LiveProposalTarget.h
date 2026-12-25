#pragma once
#include "NativeEventPacket.h"
#include <windows.h>
#include <optional>

namespace helen::script {
/** @brief Trusted native operation selected before worker launch; scripts cannot construct, replace or widen its authority. */
class LiveProposalTarget {
public:
    /** @brief Allows owned implementations to release resources after the supervisor has stopped and joined. */
    virtual ~LiveProposalTarget() = default;
    /** @brief Supplies the supervisor-owned worker exit signal before dispatch; nonwaiting targets deliberately retain no handle, while waiting targets override this lifetime hook. */
    virtual void BindWorkerLifetime(HANDLE) {}
    /** @brief Captures required native preconditions on the supervisor before dispatch; must not mutate game state. */
    virtual void Begin(const NativeEventPacket& request) = 0;
    /** @brief Returns an owned correlated result only after validating native effects; absence means revoked work, never implicit success. */
    virtual std::optional<NativeEventPacket> Apply(const NativeEventPacket& request, std::span<const double> values) = 0;
    /** @brief Drops unstarted operation authority without mutation; called on the same supervisor thread. */
    virtual void Cancel() noexcept = 0;
};
}
