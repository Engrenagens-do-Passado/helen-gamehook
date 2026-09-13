#pragma once
#include <string>

namespace helen {
class RuntimeValueStore;

/** @brief Owns one bounded proposal commit to a required, unpublished native runtime slot. */
class StartupScalarCommit final {
private:
    /** @brief Required startup-owned storage; no slot consumers may be published or mutate it concurrently. */
    RuntimeValueStore& Store;
    /** @brief Host-approved slot identifier, never selected by the worker's result. */
    const std::string SlotId;
    /** @brief Inclusive finite lower bound established by the trusted startup policy. */
    const double Minimum;
    /** @brief Inclusive finite upper bound established by the trusted startup policy. */
    const double Maximum;
    /** @brief Actual float32 slot value captured before evaluating the untrusted proposal. */
    const double ExpectedInitial;
    /** @brief Consumes the transaction on any commit attempt, including invalid proposals and stale state. */
    bool Consumed = false;
    /** @brief Validates finite float32 policy bounds and captures the required in-range stored value before evaluation. */
    static double CaptureInitial(RuntimeValueStore& store, const std::string& slotId, double minimum, double maximum);
public:
    /** @brief Requires an existing slot and valid float32 bounds before a worker may evaluate its proposal. */
    StartupScalarCommit(RuntimeValueStore& store, std::string slotId, double minimum, double maximum);
    /** @brief Prevents copying one authorized commit into multiple independently usable transactions. */
    StartupScalarCommit(const StartupScalarCommit&) = delete;
    /** @brief Prohibits replacing a transaction's required storage and approved target. */
    StartupScalarCommit& operator=(const StartupScalarCommit&) = delete;
    /** @brief Keeps transaction authority from surviving in an ambiguously moved-from object. */
    StartupScalarCommit(StartupScalarCommit&&) = delete;
    /** @brief Prevents movement from duplicating a live reference to unpublished slot storage. */
    StartupScalarCommit& operator=(StartupScalarCommit&&) = delete;
    /** @brief Commits one finite in-range value if startup state is unchanged; rejection throws without writing any slot. */
    void Commit(double value);
};
}
