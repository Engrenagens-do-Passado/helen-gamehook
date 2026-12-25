#include "VerifiedOwnerOperation.h"
#include "OwnerThreadHandoff.h"
#include <functional>
#include <optional>
#include "OwnerTransactionFixture.h"
#include <windows.h>
#include <array>
#include <chrono>
#include <iostream>
#include <semaphore>
#include <thread>

namespace {
/** @brief Retains assertions in optimized native fixtures. */
void Require(bool condition, const char* message) {
    if (!condition) { throw std::runtime_error(message); }
}
/** @brief Checks phase failure boundaries, exact propagation and absence of automatic retries or publication. */
void Failures() {
    using namespace helen::script;
    const NativeEventPacket request(31, 1, 1, std::array<double, 1>{10});
    for (int phase = 1; phase <= 5; ++phase) {
        tests::OwnerTransactionFixture transaction;
        transaction.FailurePhase = phase;
        VerifiedOwnerOperation operation(transaction);
        bool failed = false;
        try { operation.Execute(request, std::array<double, 1>{20}); }
        catch (int thrown) { failed = thrown == phase; }
        Require(failed, "Original phase exception was replaced or swallowed");
        Require(transaction.Published == 10, "Failed operation advanced published baseline");
        Require(transaction.Calls.size() == static_cast<std::size_t>(phase), "Operation skipped a phase or retried");
        Require(operation.IsLocked() == (phase >= 2), "Integrity lock began at the wrong boundary");
        transaction.FailurePhase = 0;
        if (phase == 1) {
            operation.Execute(request, std::array<double, 1>{20});
            Require(transaction.Native == 20 && transaction.Published == 20, "Explicit retry after preflight failure failed");
        } else {
            bool locked = false;
            try { operation.Execute(request, std::array<double, 1>{30}); } catch (const std::logic_error&) { locked = true; }
            Require(locked && transaction.Calls.size() == static_cast<std::size_t>(phase), "Locked operation entered native code");
        }
    }
}
/** @brief Malformed native publication is a post-mutation failure and permanently prevents a second native entry. */
void InvalidPublication() {
    using namespace helen::script;
    tests::OwnerTransactionFixture transaction;
    transaction.InvalidPublication = true;
    VerifiedOwnerOperation operation(transaction);
    const NativeEventPacket request(31,1,1,std::array<double,1>{10});
    bool rejected = false;
    try { (void)operation.Execute(request,std::array<double,1>{20}); }
    catch (const std::invalid_argument&) { rejected = true; }
    Require(rejected && operation.IsLocked() && transaction.Native == 20 && transaction.Published == 10,
        "Invalid publication was acknowledged or did not lock mutated state");
    rejected = false;
    try { (void)operation.Execute(request,std::array<double,1>{30}); }
    catch (const std::logic_error&) { rejected = true; }
    Require(rejected && transaction.Calls.size() == 5, "Invalid publication allowed a native retry");
}
/** @brief Checks owner affinity, explicit stale rejection, reentry refusal and exact successful phase order. */
void Lifecycle() {
    using namespace helen::script;
    tests::OwnerTransactionFixture transaction;
    VerifiedOwnerOperation operation(transaction);
    const NativeEventPacket request(31, 1, 1, std::array<double, 1>{10});
    bool foreignRejected = false;
    bool foreignReadRejected = false;
    std::jthread foreign([&] {
        try { operation.Execute(request, std::array<double, 1>{20}); } catch (const std::logic_error&) { foreignRejected = true; }
        try { (void)operation.IsLocked(); } catch (const std::logic_error&) { foreignReadRejected = true; }
    });
    foreign.join();
    Require(foreignRejected && foreignReadRejected && transaction.Calls.empty(), "Foreign thread accessed transaction state");
    bool reentryRejected = false;
    transaction.Reenter = [&] {
        try { operation.Execute(request, std::array<double, 1>{99}); } catch (const std::logic_error&) { reentryRejected = true; }
    };
    const NativeEventPacket publication = operation.Execute(request, std::array<double, 1>{20});
    Require(publication.EventId == 31 && publication.Ticket == 1 && publication.Generation == 1 &&
        publication.Count == 1 && publication.Values()[0] == 20, "Guard lost verified publication");
    Require(reentryRejected && !operation.IsLocked(), "Refused reentry corrupted the active transaction");
    Require(transaction.Calls == std::vector<int>({1, 2, 3, 4, 5}), "Verification/publication phase order changed");
    Require(transaction.Native == 20 && transaction.Published == 20, "Successful proposal did not publish verified state");
    bool stale = false;
    try { operation.Execute(request, std::array<double, 1>{30}); } catch (const std::runtime_error&) { stale = true; }
    Require(stale && !operation.IsLocked() && transaction.Published == 20, "Stale baseline reached mutation or locked preflight");
}
/** @brief Uses the actual handoff to prove completion follows verified publication or preserves a readback failure. */
void Handoff(bool corrupt) {
    using namespace helen::script;
    tests::OwnerTransactionFixture transaction;
    transaction.CorruptApplied = corrupt;
    VerifiedOwnerOperation operation(transaction);
    OwnerThreadHandoff handoff;
    std::binary_semaphore submitted{0};
    std::exception_ptr failure;
    std::jthread supervisor([&] {
        try {
            handoff.BindSubmitter();
            Require(handoff.TrySubmit(NativeEventPacket(31, 7, 3, std::array<double, 1>{10}),
                std::array<double, 1>{20}) == NativeSubmitStatus::Accepted, "Verified operation handoff rejected");
            Require(!handoff.TakeCompletion(), "Handoff completed before owner execution");
            submitted.release();
            Require(WaitForSingleObject(handoff.CompletionEvent(), 5000) == WAIT_OBJECT_0, "Owner completion did not arrive");
            const auto completed = handoff.TakeCompletion();
            Require(completed.has_value() && completed->Request.Ticket == 7 && completed->Request.Generation == 3,
                "Verified operation lost request correlation");
            if (corrupt) {
                Require(completed->Outcome == OwnerThreadOutcome::Failed && completed->Failure,
                    "Readback failure was acknowledged as applied");
                Require(!completed->Publication, "Failed verification exposed a successful result");
                Require(completed->MutationLocked, "Handoff lost post-mutation lock state");
                bool mismatch = false;
                try { std::rethrow_exception(completed->Failure); }
                catch (const std::runtime_error& error) { mismatch = std::string(error.what()) == "fixture readback mismatch"; }
                Require(mismatch && transaction.Published == 10, "Failed readback lost error or published unverified state");
            } else {
                Require(completed->Outcome == OwnerThreadOutcome::Applied && !completed->Failure && transaction.Published == 20,
                    "Applied completion preceded verified publication");
                Require(completed->Publication && completed->Publication->Count == 1 &&
                    completed->Publication->Values()[0] == 20, "Guard result was lost in the handoff");
            }
        } catch (...) { failure = std::current_exception(); }
    });
    const bool ready = submitted.try_acquire_for(std::chrono::seconds(5));
    if (ready) { Require(handoff.Pump(3, operation), "Owner did not execute accepted verified operation"); }
    supervisor.join();
    if (failure) { std::rethrow_exception(failure); }
    Require(ready && operation.IsLocked() == corrupt, "Handoff lost mutation uncertainty lock");
}
}
/** @brief Runs owned-memory fixtures with console-only failure reporting. */
int main() {
    SetErrorMode(0x8003);
    try {
        Failures(); Lifecycle(); InvalidPublication();
        for (int iteration = 0; iteration < 20; ++iteration) { Handoff(false); Handoff(true); }
        std::cout << "VERIFIED_OWNER_OPERATION_PASS\n"; return 0;
    }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
    catch (...) { std::cerr << "Unexpected uncaught native exception\n"; return 1; }
}
