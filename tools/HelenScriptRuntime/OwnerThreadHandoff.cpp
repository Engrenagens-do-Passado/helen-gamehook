#include "OwnerThreadHandoff.h"
#include <algorithm>
#include <stdexcept>
#include <system_error>

namespace helen::script {
OwnerThreadHandoff::OwnerThreadHandoff() : Owner(GetCurrentThreadId()), Completed(CreateSignal()), Requested(CreateSignal()) {
    static_assert(std::atomic<Phase>::is_always_lock_free && std::atomic<DWORD>::is_always_lock_free && std::atomic<bool>::is_always_lock_free);
}
void OwnerThreadHandoff::BindSubmitter() {
    const DWORD current = GetCurrentThreadId();
    DWORD expected = 0;
    if (current == Owner || !Submitter.compare_exchange_strong(expected, current)) {
        throw std::logic_error("Owner-thread handoff requires one distinct submitting thread");
    }
}
void OwnerThreadHandoff::BindNotification(const OwnerThreadNotification& notification) {
    if (GetCurrentThreadId()!=Owner || Submitter.load(std::memory_order_acquire)!=0 || Notification || Closed.load(std::memory_order_acquire)) {
        throw std::logic_error("Owner notification requires one pre-start owner binding");
    }
    Notification=&notification;
}
NativeSubmitStatus OwnerThreadHandoff::TrySubmit(const NativeEventPacket& request, std::span<const double> proposal) {
    if (Submitter.load(std::memory_order_acquire) != GetCurrentThreadId()) { return NativeSubmitStatus::WrongThread; }
    if (Closed.load(std::memory_order_acquire)) { return NativeSubmitStatus::Closed; }
    if (request.Ticket <= LastTicket || !NativeEventPacket::IsValid(request.EventId, proposal)) { return NativeSubmitStatus::Invalid; }
    Phase expected = Phase::Idle;
    if (!State.compare_exchange_strong(expected, Phase::Writing, std::memory_order_acq_rel)) { return NativeSubmitStatus::Busy; }
    Request.emplace(request);
    Publication.reset();
    MutationLocked = false;
    std::copy(proposal.begin(), proposal.end(), Proposal.begin());
    ProposalCount = proposal.size();
    Failure = nullptr;
    LastTicket = request.Ticket;
    State.store(Phase::Pending, std::memory_order_release);
    if (!SetEvent(Requested.Get())) { throw std::system_error(GetLastError(), std::system_category(), "Signal owner-thread request"); }
    if (Notification) {
        try { Notification->Notify(); }
        catch (...) { Close(); throw; }
    }
    if (Closed.load(std::memory_order_acquire)) { (void)TryCancel(); }
    return NativeSubmitStatus::Accepted;
}
bool OwnerThreadHandoff::Pump(std::uint64_t currentGeneration, OwnerThreadOperation& operation) {
    if (GetCurrentThreadId() != Owner) { throw std::logic_error("Native operation requires the bound owner thread"); }
    if (currentGeneration == 0) { throw std::invalid_argument("Owner pump requires a valid context generation"); }
    Phase expected = Phase::Pending;
    if (!State.compare_exchange_strong(expected, Phase::Running, std::memory_order_acq_rel)) { return false; }
    if (Closed.load(std::memory_order_acquire) || Request->Generation != currentGeneration) {
        Outcome = OwnerThreadOutcome::Cancelled;
    } else {
        bool executionReturned = false;
        try {
            const NativeEventPacket publication = operation.Execute(*Request, std::span(Proposal).first(ProposalCount));
            executionReturned = true;
            if (publication.EventId != Request->EventId || publication.Ticket != Request->Ticket ||
                publication.Generation != Request->Generation) {
                throw std::logic_error("Native publication differs from its retained request identity");
            }
            Publication.emplace(publication);
            Outcome = OwnerThreadOutcome::Applied;
        } catch (...) {
            Failure = std::current_exception();
            if (executionReturned) { Outcome = OwnerThreadOutcome::Faulted; }
            else {
                MutationLocked = operation.IsLocked();
                Outcome = OwnerThreadOutcome::Failed;
            }
        }
    }
    State.store(Phase::Complete, std::memory_order_release);
    Signal();
    return true;
}
std::optional<OwnerThreadCompletion> OwnerThreadHandoff::TakeCompletion() {
    RequireSubmitter();
    if (State.load(std::memory_order_acquire) != Phase::Complete) { return std::nullopt; }
    std::optional<OwnerThreadCompletion> result(std::in_place, *Request, Outcome, Failure, Publication, MutationLocked);
    Request.reset();
    Publication.reset();
    Failure = nullptr;
    State.store(Phase::Idle, std::memory_order_release);
    return result;
}
bool OwnerThreadHandoff::CancelPending() {
    RequireSubmitter();
    return TryCancel();
}
bool OwnerThreadHandoff::TryCancel() {
    Phase expected = Phase::Pending;
    if (!State.compare_exchange_strong(expected, Phase::Completing, std::memory_order_acq_rel)) { return false; }
    Failure = nullptr;
    Outcome = OwnerThreadOutcome::Cancelled;
    State.store(Phase::Complete, std::memory_order_release);
    Signal();
    return true;
}
void OwnerThreadHandoff::Close() {
    Closed.store(true, std::memory_order_release);
    (void)TryCancel();
    Signal();
}
HANDLE OwnerThreadHandoff::CompletionEvent() const noexcept { return Completed.Get(); }
HANDLE OwnerThreadHandoff::RequestEvent() const noexcept { return Requested.Get(); }
void OwnerThreadHandoff::RequireSubmitter() const {
    if (Submitter.load(std::memory_order_acquire) != GetCurrentThreadId()) { throw std::logic_error("Owner-thread handoff requires its bound submitting thread"); }
}
HANDLE OwnerThreadHandoff::CreateSignal() {
    HANDLE signal = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!signal) { throw std::system_error(GetLastError(), std::system_category(), "Create owner-thread completion event"); }
    return signal;
}
void OwnerThreadHandoff::Signal() {
    if (!SetEvent(Completed.Get())) { throw std::system_error(GetLastError(), std::system_category(), "Signal owner-thread completion"); }
}
}
