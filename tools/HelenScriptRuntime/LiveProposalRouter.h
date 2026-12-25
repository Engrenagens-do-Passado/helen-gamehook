#pragma once
#include "LiveProposalBinding.h"
#include "LiveProposalInvocation.h"
#include <optional>
#include <vector>

namespace helen::script {
/** @brief Routes a pack worker's serialized native events to explicitly prebound operations, without granting dynamic target selection. */
class LiveProposalRouter final : public LiveProposalTarget {
private:
    /** @brief Fixed native allowlist; entries and referenced targets outlive every pending invocation. */
    const std::vector<LiveProposalBinding> Bindings;
    /** @brief Absence means no target may consume a result; accessed only by the serial supervisor. */
    std::optional<LiveProposalInvocation> Pending;
public:
    /** @brief Requires one through 32 unique, nonzero native event identities before any worker starts. */
    explicit LiveProposalRouter(std::vector<LiveProposalBinding> bindings);
    /** @brief Clears any unstarted target capture after the supervisor has joined, outside concurrent callbacks. */
    ~LiveProposalRouter() override;
    /** @brief Prevents duplicating operation authority or required target references. */
    LiveProposalRouter(const LiveProposalRouter&) = delete;
    /** @brief Prevents replacing an active immutable route table. */
    LiveProposalRouter& operator=(const LiveProposalRouter&) = delete;
    /** @brief Forwards the borrowed worker-exit lifetime to every prebound native target before any event is dispatched. */
    void BindWorkerLifetime(HANDLE workerExit) override;
    /** @brief Selects only by native event ID and captures its preconditions once; overlapping operations fail. */
    void Begin(const NativeEventPacket& request) override;
    /** @brief Consumes the capture before checking identity, then delegates exactly once; all refusals revoke target authority. */
    std::optional<NativeEventPacket> Apply(const NativeEventPacket& request, std::span<const double> values) override;
    /** @brief Revokes the one captured target without touching unrelated targets or mutating native resources. */
    void Cancel() noexcept override;
};
}
