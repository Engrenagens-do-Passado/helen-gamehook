#pragma once
#include "LiveProposalTarget.h"
#include <optional>
#include <string>

namespace helen { class RuntimeValueStore; }
namespace helen::script {
/** @brief Publishes bounded worker results to one prebound native float32 slot using a captured, unchanged baseline. */
class LiveScalarTarget final : public LiveProposalTarget {
private:
    /** @brief Required store has finished registration and outlives the supervisor's joined thread and all native consumers. */
    RuntimeValueStore& Store;
    /** @brief Host-selected exclusive target; no script result contains or controls this identifier. */
    const std::string Slot;
    /** @brief Host-approved inclusive finite bound, applied before and after float32 narrowing. */
    const double Minimum;
    /** @brief Host-approved inclusive finite upper bound; cannot be modified after construction. */
    const double Maximum;
    /** @brief One captured native request identity and baseline value; absence means no application is authorized. */
    std::optional<NativeEventPacket> Pending;
public:
    /** @brief Validates an existing in-range slot and representable bounds before launch; caller owns exclusive resource claiming. */
    LiveScalarTarget(RuntimeValueStore& store, std::string slot, double minimum, double maximum);
    /** @brief Prevents duplicating a bound target's pending mutation authority. */
    LiveScalarTarget(const LiveScalarTarget&) = delete;
    /** @brief Prevents replacing immutable host authority after publication. */
    LiveScalarTarget& operator=(const LiveScalarTarget&) = delete;
    /** @brief Captures a finite in-range baseline; serial supervisor-only operation, with overlapping Begin forbidden. */
    void Begin(const NativeEventPacket& request) override;
    /** @brief Consumes the operation even on rejection; applies one bounded result only if native identity and baseline still match. */
    std::optional<NativeEventPacket> Apply(const NativeEventPacket& request, std::span<const double> values) override;
    /** @brief Revokes pending authority without touching the slot; serial supervisor-only operation. */
    void Cancel() noexcept override;
private:
    /** @brief Reads an existing in-range native value or rejects missing/changed invalid storage before evaluation. */
    double ReadBaseline() const;
};
}
