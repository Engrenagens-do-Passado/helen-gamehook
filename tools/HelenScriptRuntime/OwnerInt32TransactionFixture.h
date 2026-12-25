#pragma once
#include "OwnerThreadTransaction.h"
#include "X86OwnerInt32Binding.h"
#include <stdexcept>

namespace helen::script::tests {
/** @brief Exercises real owner-field mutation inside the production phase guard; corruption affects only fixture-owned native storage. */
class OwnerInt32TransactionFixture final : public OwnerThreadTransaction {
private:
    /** @brief Validated native binding remains owned by the enclosing fixture throughout execution. */
    const X86OwnerInt32Binding& Binding;
    /** @brief Pre-operation native identity and baseline captured without fabricating a snapshot. */
    const OwnerInt32Snapshot Baseline;
    /** @brief Owned fixture field permits deterministic external-change simulation. */
    std::int32_t& Field;
    /** @brief Zero succeeds, two changes state during stage, three corrupts readback after application. */
    const int FailureMode;
public:
    /** @brief Counts entry into the first possibly mutating phase to detect forbidden retry. */
    unsigned Stages = 0;
    /** @brief Set only after real native readback succeeds. */
    bool Published = false;
    /** @brief Captures an actual baseline before testing the production transaction wrapper. */
    OwnerInt32TransactionFixture(const X86OwnerInt32Binding& binding, std::int32_t& field, int failureMode)
        : Binding(binding), Baseline(binding.Capture()), Field(field), FailureMode(failureMode) {}
    /** @brief Checks immutable fixture request/proposal and native writable readiness without entering mutation. */
    void Preflight(const NativeEventPacket& request, std::span<const double> proposal) override {
        if (request.Values().size() != 1 || request.Values()[0] != Baseline.Value || proposal.size() != 1 || proposal[0] != 2) {
            throw std::invalid_argument("Owner integer transaction fixture received unexpected values");
        }
        Binding.RequireReady(Baseline,2);
    }
    /** @brief Models the stage boundary and optional intervening external field change. */
    void Stage() override {
        ++Stages;
        if (FailureMode == 2) { Field = 0; }
    }
    /** @brief Uses the actual conditional-write primitive, optionally corrupting only owned state after it returns. */
    void Apply() override {
        Binding.Apply(Baseline,2);
        if (FailureMode == 3) { Field = 0; }
    }
    /** @brief Reads back real memory and original owner identity through the production primitive. */
    void Verify() override { Binding.Verify(Baseline,2); }
    /** @brief Exposes successful fixture publication only through the final verified phase. */
    std::vector<double> Publish() override { Published = true; return {static_cast<double>(Field)}; }
};
}
