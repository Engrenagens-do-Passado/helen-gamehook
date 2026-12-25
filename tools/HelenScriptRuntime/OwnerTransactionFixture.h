#pragma once
#include "ReadableOwnerThreadTransaction.h"
#include <functional>
#include <optional>
#include <stdexcept>
#include <vector>
#include <limits>

namespace helen::script::tests {
/** @brief Owned-state transaction fixture; failures occur before publication and never touch game resources. */
class OwnerTransactionFixture final : public ReadableOwnerThreadTransaction {
public:
    /** @brief Zero allows success; one through five fail at the corresponding transaction phase. */
    int FailurePhase = 0;
    /** @brief Models a native operation returning with the wrong actual state, detected only by readback. */
    bool CorruptApplied = false;
    /** @brief Injects a non-finite publication after valid native readback to exercise the guard's result validation boundary. */
    bool InvalidPublication = false;
    /** @brief Ordered phase visits expose skipped verification, retries and late publication. */
    std::vector<int> Calls;
    /** @brief Represents externally observable native state before and after Apply. */
    double Native = 10;
    /** @brief Last verified published baseline; must remain unchanged on any failed request. */
    double Published = 10;
    /** @brief Exact staged value established only after successful preflight. */
    double Staged = 10;
    /** @brief Explicit absence until preflight validates a proposal. */
    std::optional<double> Selected;
    /** @brief Optional test-only reentry callback invoked during preflight. */
    std::function<void()> Reenter;
    /** @brief This fixture exposes exactly one actual native value, never its cached successful publication. */
    std::size_t StateValueCount() const noexcept override { return 1; }
    /** @brief Returns fixture-owned native storage without executing or recording mutation phases. */
    std::vector<double> ReadState() const override { return {Native}; }
    /** @brief The fixture's sole readable field is native storage, with explicit refusal outside its domain. */
    double ReadField(std::uint32_t field) const override {
        if (field!=0) { throw std::invalid_argument("Fixture native field is out of range"); }
        return Native;
    }
    /** @brief Checks original baseline separately from the worker proposal and retains only valid selection. */
    void Preflight(const NativeEventPacket& request, std::span<const double> proposal) override {
        Visit(1);
        if (request.Values().size() != 1 || proposal.size() != 1 || request.Values()[0] != Native) {
            throw std::runtime_error("stale fixture baseline");
        }
        if (Reenter) { Reenter(); }
        Selected = proposal[0];
    }
    /** @brief Stages the validated target; injected failure represents potentially partial staging. */
    void Stage() override { Visit(2); Staged = Selected.value(); }
    /** @brief Changes actual owned state, never the published baseline. */
    void Apply() override { Visit(3); Native = CorruptApplied ? Staged + 1 : Staged; }
    /** @brief Requires actual state to equal the preflight selection before publication. */
    void Verify() override {
        Visit(4);
        if (Native != Selected.value()) { throw std::runtime_error("fixture readback mismatch"); }
    }
    /** @brief Publishes verified state; injected failure occurs before the fixture's atomic assignment. */
    std::vector<double> Publish() override {
        Visit(5);
        if (InvalidPublication) { return {std::numeric_limits<double>::infinity()}; }
        Published = Native;
        return {Native};
    }
private:
    /** @brief Records one entry and preserves a distinct thrown value for exception propagation checks. */
    void Visit(int phase) {
        Calls.push_back(phase);
        if (phase == FailurePhase) { throw phase; }
    }
};
}
