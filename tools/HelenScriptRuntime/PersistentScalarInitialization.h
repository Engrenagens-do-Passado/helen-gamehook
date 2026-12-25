#pragma once
#include "PersistentIniSetting.h"
#include "LiveProposalTarget.h"
#include "LiveEventContract.h"
#include <array>
#include <memory>

namespace helen::script {
/** @brief One-shot read-only initialization of an approved scalar from captured persistent input; never owns a file writer. */
class PersistentScalarInitialization final {
private:
    /** @brief Native selector owns the exact paths and key and outlives this initialization operation. */
    PersistentIniSetting& Setting;
    /** @brief Existing scalar publisher retains its own bounds and compare/exchange baseline. */
    LiveProposalTarget& Target;
    /** @brief Approved numeric shapes and identity, copied before worker activation. */
    const LiveEventContract Contract;
    /** @brief Initialization-only correlation cannot collide with a callable menu event. */
    const NativeEventPacket Request;
    /** @brief Irreversible one-shot admission; cancellation and failure do not permit startup retries. */
    bool Used = false;
    /** @brief Captured original exists only while awaiting the initialized worker's numeric reply. */
    std::unique_ptr<const PersistentIniSnapshot> Pending;
public:
    /** @brief Borrows fully approved native owners; binding must ensure Target is scalar-only and the event cannot be submitted live. */
    PersistentScalarInitialization(PersistentIniSetting& setting, LiveProposalTarget& target, LiveEventContract contract);
    /** @brief Releases outstanding scalar authority while its borrowed native owners still exist. */
    ~PersistentScalarInitialization();
    /** @brief Prevents duplicating one-shot scalar publication authority. */
    PersistentScalarInitialization(const PersistentScalarInitialization&) = delete;
    /** @brief Prevents replacing captured initialization identity. */
    PersistentScalarInitialization& operator=(const PersistentScalarInitialization&) = delete;
    /** @brief Captures exact original and scalar baselines and returns [present, int32 value]; absent payload is inactive zero. */
    std::array<double, 2> Begin();
    /** @brief Revalidates the unchanged original and publishes the admitted scalar without writing any INI bytes. */
    void Apply(std::span<const double> values);
    /** @brief Revokes unfinished initialization without changing the original or retrying native publication. */
    void Cancel() noexcept;
    /** @brief Returns the fixed initialization-only event identity for supervised worker dispatch. */
    std::uint32_t EventId() const noexcept;
};
}
