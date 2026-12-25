#pragma once
#include "OwnerThreadTransaction.h"
#include "X86PayloadApplication.h"
#include <algorithm>
#include <array>
#include <vector>

namespace helen::script::tests {
/** @brief Exercises actual payload application/readback under the production phase lock using only owned fixture memory. */
class PayloadApplicationTransactionFixture final : public OwnerThreadTransaction {
private:
    /** @brief Required native application composition outlives this fixture transaction. */
    const X86PayloadApplication& Application;
    /** @brief Complete copied pre-operation fixture payload. */
    const std::vector<std::byte> Baseline;
    /** @brief Complete copied input for the fixed no-save ABI. */
    const std::vector<std::byte> Incoming;
    /** @brief Owned renderer mirror used to simulate failed engine readback after mutation. */
    std::int32_t& Mirror;
    /** @brief Enables deterministic post-Apply mirror corruption, never hidden recovery. */
    const bool CorruptMirror;
public:
    /** @brief Counts entry into the first potentially mutating transaction phase. */
    unsigned Stages = 0;
    /** @brief Becomes true only after successful complete native verification. */
    bool Published = false;
    /** @brief Retains validated fixture inputs without applying or publishing settings. */
    PayloadApplicationTransactionFixture(const X86PayloadApplication& application, std::span<const std::byte> baseline,
        std::span<const std::byte> incoming, std::int32_t& mirror, bool corruptMirror)
        : Application(application), Baseline(baseline.begin(),baseline.end()), Incoming(incoming.begin(),incoming.end()),
          Mirror(mirror), CorruptMirror(corruptMirror) {}
    /** @brief Requires the fixed fixture request/proposal and readiness before entering any mutation phase. */
    void Preflight(const NativeEventPacket& request, std::span<const double> proposal) override {
        const std::array<double,2> expected{23,41};
        if (!std::equal(expected.begin(),expected.end(),request.Values().begin(),request.Values().end()) ||
            !std::equal(expected.begin(),expected.end(),proposal.begin(),proposal.end())) {
            throw std::invalid_argument("Payload transaction fixture received unexpected values");
        }
        Application.RequireReady(Baseline,Incoming);
    }
    /** @brief Records the phase boundary; this fixture does not simulate file-routing behavior. */
    void Stage() override { ++Stages; }
    /** @brief Executes the real fixed-ABI fixture once, optionally corrupting owned mirror readback afterward. */
    void Apply() override {
        Application.Apply(Baseline,Incoming);
        if (CorruptMirror) { Mirror = 0; }
    }
    /** @brief Reads actual payload/control/mirror storage through production bindings. */
    void Verify() override { Application.Verify(Incoming,std::array<double,2>{23,41},3); }
    /** @brief Records publication only when all prior phases return successfully. */
    std::vector<double> Publish() override { Published = true; return {23,41}; }
};
}
