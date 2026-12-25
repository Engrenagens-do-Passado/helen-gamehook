#pragma once
#include "LiveProposalTarget.h"
#include "LiveNumberConstraint.h"
#include "PersistentIniWriter.h"
#include "PersistentScalarOperation.h"
#include <HelenHook/RuntimeValueStore.h>

namespace helen::script {
/** @brief Serial native target coupling one approved integer INI value to one float32 slot; uncertain partial publication retains recovery and never retries. */
class LivePersistentScalarTarget final : public LiveProposalTarget {
private:
    /** @brief Required native setting owner fixes file candidates, section and key independently of proposals. */
    PersistentIniSetting& Setting;
    /** @brief Registered native storage outlives this target and all bound consumers. */
    RuntimeValueStore& Store;
    /** @brief Host-owned exclusive slot identifier, never supplied by a worker result. */
    const std::string Slot;
    /** @brief Integral int32 interval admitted for the one persistent value. */
    const LiveNumberConstraint PersistentRange;
    /** @brief Finite float32-representable bounds checked both before and after narrowing. */
    const LiveNumberConstraint ScalarRange;
    /** @brief Owns one persistent transaction at a time and its sticky recovery state. */
    PersistentIniWriter Writer;
    /** @brief Only the serial supervisor owns pending authority; cancellation discards it without writing. */
    std::unique_ptr<const PersistentScalarOperation> Pending;
public:
    /** @brief Binds existing native owners and finite scalar/integer bounds; caller must separately enforce own-pack resource claims. */
    LivePersistentScalarTarget(PersistentIniSetting& setting, FileWriteRoutingService& routing, RuntimeValueStore& store,
        std::string slot, std::int32_t persistentMinimum, std::int32_t persistentMaximum, double scalarMinimum, double scalarMaximum);
    /** @brief Prevents duplicating pending native mutation authority. */
    LivePersistentScalarTarget(const LivePersistentScalarTarget&) = delete;
    /** @brief Prevents replacing immutable host approval or its recovery owner. */
    LivePersistentScalarTarget& operator=(const LivePersistentScalarTarget&) = delete;
    /** @brief Captures file and scale before evaluation; rejects overlapping work, locked recovery and unstable scalar capture. */
    void Begin(const NativeEventPacket& request) override;
    /** @brief Consumes one result [persistent integer, scalar], saves first, then makes one scalar CAS and completes checked recovery cleanup. */
    std::optional<NativeEventPacket> Apply(const NativeEventPacket& request, std::span<const double> values) override;
    /** @brief Discards unstarted authority only; already admitted file mutation is not an asynchronous rollback operation. */
    void Cancel() noexcept override;
    /** @brief Reports whether uncertain publication has permanently disabled this writer. */
    bool IsLocked() const noexcept;
    /** @brief Exposes retained backup location to trusted host diagnostics, never as worker path authority. */
    const std::optional<std::filesystem::path>& RecoveryPath() const noexcept;
private:
    /** @brief Requires an existing finite in-range native slot value; missing/invalid storage is never repaired with a default. */
    double ReadBaseline() const;
    /** @brief Compares exact promoted scalar representations, retaining signed-zero stale-state checks. */
    static bool SameScalar(double left, double right) noexcept;
};
}
