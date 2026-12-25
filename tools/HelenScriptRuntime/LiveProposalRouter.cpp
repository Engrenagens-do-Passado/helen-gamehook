#include "LiveProposalRouter.h"
#include <stdexcept>
#include <utility>

namespace helen::script {
LiveProposalRouter::LiveProposalRouter(std::vector<LiveProposalBinding> bindings) : Bindings(std::move(bindings)) {
    if (Bindings.empty() || Bindings.size() > 32) { throw std::invalid_argument("Live router requires one to 32 native operations"); }
    for (std::size_t index = 0; index < Bindings.size(); ++index) {
        if (Bindings[index].EventId == 0) { throw std::invalid_argument("Live router event identity must be nonzero"); }
        for (std::size_t prior = 0; prior < index; ++prior) {
            if (Bindings[prior].EventId == Bindings[index].EventId) { throw std::invalid_argument("Live router event identity is ambiguous"); }
        }
    }
}
LiveProposalRouter::~LiveProposalRouter() { Cancel(); }
void LiveProposalRouter::BindWorkerLifetime(HANDLE workerExit) {
    if (Pending) { throw std::logic_error("Cannot bind worker lifetime during a captured operation"); }
    for (const LiveProposalBinding& binding : Bindings) { binding.Target.BindWorkerLifetime(workerExit); }
}
void LiveProposalRouter::Begin(const NativeEventPacket& request) {
    if (Pending) { throw std::logic_error("Live router already has a captured operation"); }
    for (const LiveProposalBinding& binding : Bindings) {
        if (binding.EventId == request.EventId) {
            try {
                binding.Target.Begin(request);
                Pending.emplace(request, binding.Target);
            } catch (...) { binding.Target.Cancel(); throw; }
            return;
        }
    }
    throw std::invalid_argument("Native event has no approved live operation");
}
std::optional<NativeEventPacket> LiveProposalRouter::Apply(const NativeEventPacket& request, std::span<const double> values) {
    if (!Pending) { throw std::logic_error("Live router has no captured operation"); }
    const LiveProposalInvocation invocation = *Pending;
    Pending.reset();
    try {
        if (request.EventId != invocation.Request.EventId || request.Ticket != invocation.Request.Ticket ||
            request.Generation != invocation.Request.Generation) {
            throw std::invalid_argument("Live router proposal mismatches the captured native identity");
        }
        return invocation.Target.Apply(request, values);
    } catch (...) { invocation.Target.Cancel(); throw; }
}
void LiveProposalRouter::Cancel() noexcept {
    if (Pending) {
        const LiveProposalInvocation invocation = *Pending;
        Pending.reset();
        invocation.Target.Cancel();
    }
}
}
