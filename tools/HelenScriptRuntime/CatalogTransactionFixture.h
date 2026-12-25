#pragma once
#include "CatalogOwnerThreadTransaction.h"
#include "OwnerTransactionFixture.h"

namespace helen::script::tests {
/** @brief Supplies mutable catalog facts independently of a real fixture transaction, without accessing a game or device. */
class CatalogTransactionFixture final : public CatalogOwnerThreadTransaction {
public:
    /** @brief Existing mutation fixture retains its full verification and failure behavior. */
    OwnerTransactionFixture State;
    /** @brief Provider data copied on explicit capture, never consulted by snapshot reads. */
    std::vector<double> Values{1280,720,1920,1080};
    /** @brief Allows capture failure without changing ordinary scalar availability. */
    bool FailCapture=false;
    /** @brief Counts provider calls so indexed reads cannot secretly recapture. */
    mutable unsigned Captures=0;
    /** @brief Approves exactly one bounded catalog identity. */
    std::size_t CatalogCount() const noexcept override { return 1; }
    /** @brief Copies current fixture facts or throws before publication. */
    std::vector<double> CaptureCatalog(std::uint32_t catalog) const override {
        ++Captures;
        if (catalog!=0 || FailCapture) { throw std::runtime_error("Fixture catalog unavailable"); }
        return Values;
    }
    /** @brief Preserves the existing single scalar read capability. */
    std::size_t StateValueCount() const noexcept override { return State.StateValueCount(); }
    /** @brief Reads actual fixture storage rather than catalog data. */
    std::vector<double> ReadState() const override { return State.ReadState(); }
    /** @brief Delegates exact scalar bounds to the state fixture. */
    double ReadField(std::uint32_t field) const override { return State.ReadField(field); }
    /** @brief Retains original stale-baseline validation. */
    void Preflight(const NativeEventPacket& request,std::span<const double> proposal) override { State.Preflight(request,proposal); }
    /** @brief Retains the fixture's potentially mutating staging phase. */
    void Stage() override { State.Stage(); }
    /** @brief Applies only fixture-owned scalar state. */
    void Apply() override { State.Apply(); }
    /** @brief Verifies the selected fixture scalar before publication. */
    void Verify() override { State.Verify(); }
    /** @brief Publishes only verified scalar state, not catalog values. */
    std::vector<double> Publish() override { return State.Publish(); }
};
}
