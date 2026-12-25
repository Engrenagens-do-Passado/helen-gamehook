#pragma once
#include "LiveProposalTarget.h"
#include "LiveIniOperation.h"
#include "IniNumericBinding.h"
#include <HelenHook/SessionIniOverlay.h>
#include <memory>
#include <vector>

namespace helen::script {
/** @brief Applies serialized, bounded worker proposals only to prebound fields of a captured session INI. */
class LiveIniTarget final : public LiveProposalTarget {
private:
    /** @brief Required publisher outlives this target and the supervisor's joined thread. */
    helen::SessionIniOverlay& Overlay;
    /** @brief Immutable ordered native field declarations; no result may introduce an identifier or path. */
    const std::vector<IniNumericBinding> Bindings;
    /** @brief Nonzero native authorization mask, restricted to the declared field count. */
    const std::uint32_t AllowedMask;
    /** @brief Absence means no proposal has mutation authority; only the serial supervisor accesses this state. */
    std::unique_ptr<const LiveIniOperation> Pending;
public:
    /** @brief Validates one to 31 distinct bindings and their native authorization mask before launch. */
    LiveIniTarget(helen::SessionIniOverlay& overlay, std::vector<IniNumericBinding> bindings, std::uint32_t allowedMask);
    /** @brief Prevents duplicating pending publication authority. */
    LiveIniTarget(const LiveIniTarget&) = delete;
    /** @brief Prevents substituting immutable native resource ownership. */
    LiveIniTarget& operator=(const LiveIniTarget&) = delete;
    /** @brief Requires an approved requested mask in element zero and captures both files before evaluation. */
    void Begin(const NativeEventPacket& request) override;
    /** @brief Consumes once, validates the entire masked batch, then publishes against the captured baseline. */
    std::optional<NativeEventPacket> Apply(const NativeEventPacket& request, std::span<const double> values) override;
    /** @brief Discards unstarted authority without writing any file. */
    void Cancel() noexcept override;
private:
    /** @brief Rejects nonintegral, negative or unauthorized mask bits before an integer conversion. */
    static std::uint32_t ReadMask(double value, std::uint32_t allowed);
};
}
