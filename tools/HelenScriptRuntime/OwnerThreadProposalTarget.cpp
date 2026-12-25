#include "OwnerThreadProposalTarget.h"
#include "NativeOperationFailure.h"
#include <algorithm>
#include <stdexcept>
#include <system_error>

namespace helen::script {
OwnerThreadProposalTarget::OwnerThreadProposalTarget(NativeEventMailbox& source, OwnerThreadHandoff& handoff)
    : Source(source), Handoff(handoff) {}
void OwnerThreadProposalTarget::BindWorkerLifetime(HANDLE workerExit) {
    if (!workerExit || workerExit == INVALID_HANDLE_VALUE || WaitForSingleObject(workerExit, 0) != WAIT_TIMEOUT) {
        throw std::invalid_argument("Owner-thread target requires a valid live worker exit signal");
    }
    if (Submitter.load(std::memory_order_acquire) == 0) {
        Handoff.BindSubmitter();
        Submitter.store(GetCurrentThreadId(), std::memory_order_release);
    }
    RequireSubmitter();
    if (Pending || (WorkerExit && *WorkerExit != workerExit)) { throw std::logic_error("Owner-thread worker lifetime cannot be replaced"); }
    WorkerExit = workerExit;
}
void OwnerThreadProposalTarget::Begin(const NativeEventPacket& request) {
    RequireSubmitter();
    if (!WorkerExit) { throw std::logic_error("Owner-thread target has no worker lifetime binding"); }
    if (WorkerExited()) { throw std::runtime_error("Live worker exited before owner-thread operation"); }
    if (Pending) { throw std::logic_error("Owner-thread target already captured a request"); }
    Pending.emplace(request);
}
std::optional<NativeEventPacket> OwnerThreadProposalTarget::Apply(const NativeEventPacket& request, std::span<const double> values) {
    RequireSubmitter();
    if (!Pending) { throw std::logic_error("Owner-thread target requires a captured native request"); }
    const NativeEventPacket captured = *Pending;
    Pending.reset();
    if (request.EventId != captured.EventId || request.Ticket != captured.Ticket || request.Generation != captured.Generation ||
        !std::equal(request.Values().begin(), request.Values().end(), captured.Values().begin(), captured.Values().end())) {
        throw std::invalid_argument("Owner-thread proposal differs from its captured native request");
    }
    if (!IsCurrent(request)) { return std::nullopt; }
    const NativeSubmitStatus submitted = Handoff.TrySubmit(request, values);
    if (submitted != NativeSubmitStatus::Accepted) {
        if (submitted == NativeSubmitStatus::Closed && !IsCurrent(request)) { return std::nullopt; }
        throw std::runtime_error("Owner-thread proposal was not admitted to its native handoff");
    }
    return Await(request);
}
std::optional<NativeEventPacket> OwnerThreadProposalTarget::Await(const NativeEventPacket& request) {
    bool revoked = false;
    bool workerLost = false;
    for (;;) {
        if (!workerLost && WorkerExited()) {
            workerLost = true;
            revoked = true;
            Handoff.Close();
        }
        const auto completion = Handoff.TakeCompletion();
        if (completion) {
            if (completion->Request.EventId != request.EventId || completion->Request.Ticket != request.Ticket || completion->Request.Generation != request.Generation) {
                throw std::logic_error("Owner-thread completion identity differs from the captured request");
            }
            if (workerLost) { throw std::runtime_error("Live worker exited during owner-thread operation"); }
            if (completion->Outcome == OwnerThreadOutcome::Faulted) { std::rethrow_exception(completion->Failure); }
            if (completion->Outcome == OwnerThreadOutcome::Failed) {
                throw NativeOperationFailure(completion->Failure, completion->MutationLocked ?
                    NativeOperationOutcome::Locked : NativeOperationOutcome::Rejected);
            }
            if (completion->Outcome == OwnerThreadOutcome::Cancelled && IsCurrent(request)) {
                throw std::runtime_error("Owner operation cancelled while its source request remained active");
            }
            if (!IsCurrent(request)) { return std::nullopt; }
            if (completion->Outcome != OwnerThreadOutcome::Applied || !completion->Publication) {
                throw std::logic_error("Applied native operation has no verified publication");
            }
            return completion->Publication;
        }
        if (!revoked && !IsCurrent(request)) {
            revoked = true;
            if (Source.IsClosed()) { Handoff.Close(); }
            else { (void)Handoff.CancelPending(); }
            continue;
        }
        const HANDLE events[]{Handoff.CompletionEvent(), *WorkerExit, Source.StopEvent(), Source.RequestEvent()};
        const DWORD count = revoked ? 1 : 4;
        const DWORD signalled = WaitForMultipleObjects(count, events, FALSE, INFINITE);
        if (signalled < WAIT_OBJECT_0 || signalled >= WAIT_OBJECT_0 + count) {
            throw std::system_error(GetLastError(), std::system_category(), "Wait for owner-thread operation");
        }
    }
}
bool OwnerThreadProposalTarget::WorkerExited() const {
    const DWORD result = WaitForSingleObject(*WorkerExit, 0);
    if (result == WAIT_OBJECT_0) { return true; }
    if (result == WAIT_TIMEOUT) { return false; }
    throw std::system_error(GetLastError(), std::system_category(), "Check owner-thread worker lifetime");
}
void OwnerThreadProposalTarget::Cancel() noexcept {
    const DWORD submitter = Submitter.load(std::memory_order_acquire);
    if (submitter == 0) { return; }
    if (submitter != GetCurrentThreadId()) { std::terminate(); }
    Pending.reset();
}
bool OwnerThreadProposalTarget::IsCurrent(const NativeEventPacket& request) const noexcept {
    return !Source.IsClosed() && Source.Generation() == request.Generation;
}
void OwnerThreadProposalTarget::RequireSubmitter() const {
    if (Submitter.load(std::memory_order_acquire) != GetCurrentThreadId()) { throw std::logic_error("Owner-thread target requires its bound supervisor"); }
}
}
