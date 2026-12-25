#pragma once
#include "OwnerThreadProposalTarget.h"
#include "OwnerTransactionFixture.h"
#include "VerifiedOwnerOperation.h"
#include "LiveProposalRouter.h"
#include "LiveScalarTarget.h"
#include "LiveWorkerSupervisor.h"
#include <HelenHook/RuntimeValueStore.h>
#include <array>
#include <stdexcept>

namespace helen::script::tests {
/** @brief Exercises real LPAC dispatch, owner-thread mutation failures and continued unrelated target service using fixture-owned state only. */
class OwnerFailureWorkerFixture final {
public:
    /** @brief Runs preflight rejection, sticky mutation failure, locked retry and an unrelated successful event on one retained worker. */
    static void Run(const PinnedWorkerImage& image, PSID sid) {
        RuntimeValueStore store;
        Require(store.RegisterSlot({"fixture.value","float32",1}), "Failure fixture slot unavailable");
        NativeEventMailbox mailbox;
        OwnerThreadHandoff handoff;
        OwnerTransactionFixture transaction;
        VerifiedOwnerOperation operation(transaction);
        OwnerThreadProposalTarget ownerTarget(mailbox,handoff);
        LiveScalarTarget scalarTarget(store,"fixture.value",0,32);
        LiveProposalRouter router({{31,ownerTarget},{9,scalarTarget}});
        const std::vector<LiveNumberConstraint> values{LiveNumberConstraint(0,32,true)};
        const std::vector<LiveEventContract> contracts{LiveEventContract(31,values,values),LiveEventContract(9,values,values)};
        LiveWorkerSupervisor supervisor(mailbox,image,sid,contracts,&router);
        supervisor.Start("helen.onEvent(()=>[20]);");
        transaction.FailurePhase = 1;
        const auto rejected = SubmitOwner(mailbox,handoff,operation);
        Require(rejected.Outcome == NativeOperationOutcome::Rejected && rejected.Failure && !operation.IsLocked() &&
            transaction.Native == 10 && supervisor.State() == LiveSupervisorState::Ready, "Preflight rejection killed worker or mutated state");
        bool preserved = false;
        try { std::rethrow_exception(rejected.Failure); } catch (int phase) { preserved = phase == 1; }
        Require(preserved, "Native failure lost its original non-standard exception");
        transaction.FailurePhase = 2;
        const auto locked = SubmitOwner(mailbox,handoff,operation);
        Require(locked.Outcome == NativeOperationOutcome::Locked && operation.IsLocked() &&
            supervisor.State() == LiveSupervisorState::Ready, "Mutation failure did not retain independent lock state");
        const auto calls = transaction.Calls.size();
        const auto retry = SubmitOwner(mailbox,handoff,operation);
        Require(retry.Outcome == NativeOperationOutcome::Locked && transaction.Calls.size() == calls,
            "Locked retry reentered native transaction");
        std::uint64_t ticket = 0;
        Require(mailbox.TrySubmit(9,std::array<double,1>{1},ticket) == NativeSubmitStatus::Accepted,
            "Unrelated operation could not be submitted after native failure");
        const auto unrelated = Consume(mailbox);
        Require(unrelated.Outcome == NativeOperationOutcome::Succeeded && unrelated.Packet.EventId == 9 &&
            unrelated.Packet.Ticket == ticket && unrelated.Packet.Count == 1 && unrelated.Packet.Values()[0] == 20 &&
            store.TryGetDouble("fixture.value") == 20 && supervisor.State() == LiveSupervisorState::Ready,
            "Native failure poisoned unrelated target or supervisor");
        supervisor.Stop();
    }
private:
    /** @brief Converts a failed production observation into a console fixture error. */
    static void Require(bool condition,const char* message) { if (!condition) { throw std::runtime_error(message); } }
    /** @brief Waits only in the fixture harness, then consumes the explicit native disposition under its original identity. */
    static NativeEventCompletion Consume(NativeEventMailbox& mailbox) {
        const HANDLE signals[]{mailbox.CompletionEvent(),mailbox.StopEvent()};
        Require(WaitForMultipleObjects(2,signals,FALSE,5000) == WAIT_OBJECT_0, "Native disposition never reached mailbox");
        const auto completion = mailbox.TakeOutcome();
        Require(completion.has_value(), "Signalled native disposition missing");
        return *completion;
    }
    /** @brief Submits one owner operation and enters the real nonwaiting pump after an explicit fixture notification, never a guessed delay. */
    static NativeEventCompletion SubmitOwner(NativeEventMailbox& mailbox,OwnerThreadHandoff& handoff,VerifiedOwnerOperation& operation) {
        std::uint64_t ticket = 0;
        Require(mailbox.TrySubmit(31,std::array<double,1>{10},ticket) == NativeSubmitStatus::Accepted, "Owner failure request refused");
        Require(WaitForSingleObject(handoff.RequestEvent(),5000) == WAIT_OBJECT_0, "Owner failure request not handed off");
        Require(handoff.Pump(mailbox.Generation(),operation), "Owner failure request not pumped");
        const auto completion = Consume(mailbox);
        Require(completion.Packet.EventId == 31 && completion.Packet.Ticket == ticket && completion.Packet.Generation == mailbox.Generation(),
            "Native failure lost request correlation");
        return completion;
    }
};
}
