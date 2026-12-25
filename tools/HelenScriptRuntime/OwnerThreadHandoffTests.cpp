#include "OwnerThreadHandoff.h"
#include "OwnerThreadFixtureOperation.h"
#include <array>
#include <chrono>
#include <iostream>
#include <limits>
#include <semaphore>
#include <thread>

namespace {
/** @brief Fails a native contract check without allowing assertions to disappear from Release builds. */
void Require(bool condition, const char* message) {
    if (!condition) { throw std::runtime_error(message); }
}
/** @brief Checks producer-side result correlation and preserved exceptions after an event-driven notification. */
void Complete(helen::script::OwnerThreadHandoff& queue, std::uint64_t ticket, helen::script::OwnerThreadOutcome outcome) {
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    for (;;) {
        const auto result = queue.TakeCompletion();
        if (result) {
            Require(result->Request.Ticket == ticket && result->Request.EventId == 31 && result->Request.Generation == 1, "Completion identity changed");
            Require(result->Outcome == outcome, "Completion outcome changed");
            if (outcome == helen::script::OwnerThreadOutcome::Applied) {
                Require(result->Publication.has_value(), "Successful native publication was lost");
                const auto& publication = *result->Publication;
                Require(publication.EventId == 31 && publication.Ticket == ticket && publication.Generation == 1,
                    "Verified publication identity changed");
                Require(publication.Count == 1 && publication.Values()[0] == (ticket == 2 ? 43 : 89),
                    "Handoff echoed proposal instead of native result");
            } else { Require(!result->Publication, "Failed or cancelled work leaked a publication"); }
            if (outcome == helen::script::OwnerThreadOutcome::Failed) {
                Require(static_cast<bool>(result->Failure), "Failure exception was lost");
                try { std::rethrow_exception(result->Failure); }
                catch (const std::runtime_error& error) { Require(std::string(error.what()) == "fixture operation failure", "Failure message changed"); }
            } else { Require(!result->Failure, "Successful/cancelled work fabricated an exception"); }
            return;
        }
        Require(std::chrono::steady_clock::now() < end, "Completion deadline expired");
        Require(WaitForSingleObject(queue.CompletionEvent(), 5000) == WAIT_OBJECT_0, "Completion wake failed");
    }
}
/** @brief Runs actual owner/submitting threads with fixed rendezvous points, not sleeps or guessed scheduler timing. */
void Run() {
    using namespace helen::script;
    OwnerThreadHandoff queue;
    tests::OwnerThreadFixtureOperation operation;
    const NativeEventPacket ownerRequest(31, 1, 1, std::array<double, 1>{42});
    Require(queue.TrySubmit(ownerRequest, ownerRequest.Values()) == NativeSubmitStatus::WrongThread, "Owner submitted supervisor work");
    std::counting_semaphore<8> submitted{0};
    std::exception_ptr failure;
    std::jthread supervisor([&] {
        try {
            queue.BindSubmitter();
            bool wrongPump = false;
            try { (void)queue.Pump(1, operation); } catch (const std::logic_error&) { wrongPump = true; }
            Require(wrongPump, "Submitter executed owner pump");
            Require(queue.TrySubmit(ownerRequest, std::array<double, 1>{std::numeric_limits<double>::infinity()}) == NativeSubmitStatus::Invalid, "Nonfinite proposal admitted");
            Require(queue.TrySubmit(ownerRequest, std::array<double, 65>{}) == NativeSubmitStatus::Invalid, "Oversized proposal admitted");
            Require(queue.TrySubmit(ownerRequest, ownerRequest.Values()) == NativeSubmitStatus::Accepted, "First work refused");
            Require(queue.TrySubmit(NativeEventPacket(31, 2, 1, std::array<double, 1>{7}), std::array<double, 1>{7}) == NativeSubmitStatus::Busy, "Pending work did not occupy capacity");
            Require(queue.CancelPending(), "Pending cancellation failed");
            Require(queue.TrySubmit(NativeEventPacket(31, 2, 1, std::array<double, 1>{7}), std::array<double, 1>{7}) == NativeSubmitStatus::Busy, "Unread cancellation released capacity early");
            Complete(queue, 1, OwnerThreadOutcome::Cancelled);
            Require(queue.TrySubmit(ownerRequest, ownerRequest.Values()) == NativeSubmitStatus::Invalid, "Completed ticket replay was accepted");
            const std::array<double, 4> values{42, 99, 7, 88};
            const std::array<OwnerThreadOutcome, 4> outcomes{OwnerThreadOutcome::Applied, OwnerThreadOutcome::Failed, OwnerThreadOutcome::Cancelled, OwnerThreadOutcome::Applied};
            for (std::size_t index = 0; index < values.size(); ++index) {
                std::array<double, 1> input{values[index]};
                Require(queue.TrySubmit(NativeEventPacket(31, index + 2, 1, std::array<double, 1>{123}), input) == NativeSubmitStatus::Accepted, "Sequential work refused");
                input[0] = -123;
                submitted.release();
                if (index == 3) {
                    Require(operation.Started.try_acquire_for(std::chrono::seconds(5)), "Operation never started");
                    queue.Close();
                    Require(!queue.CancelPending(), "Running operation was rolled back as pending");
                    operation.Finish.release();
                }
                Complete(queue, index + 2, outcomes[index]);
            }
            Require(queue.TrySubmit(NativeEventPacket(31, 6, 1, std::array<double, 1>{42}), std::array<double, 1>{42}) == NativeSubmitStatus::Closed, "Closed handoff reopened");
        } catch (...) { failure = std::current_exception(); submitted.release(); }
    });
    for (unsigned index = 0; index < 4; ++index) {
        Require(submitted.try_acquire_for(std::chrono::seconds(5)), "Submitter rendezvous expired");
        if (index == 0) {
            bool invalidGeneration = false;
            try { (void)queue.Pump(0, operation); } catch (const std::invalid_argument&) { invalidGeneration = true; }
            Require(invalidGeneration, "Zero generation was accepted");
        }
        (void)queue.Pump(index == 2 ? 2 : 1, operation);
    }
    supervisor.join();
    if (failure) { std::rethrow_exception(failure); }
    Require(operation.Calls == 3 && operation.Value == 88 && operation.OriginalValue == 123, "Cancelled work executed or original/proposed payload changed");
    Require(!queue.Pump(1, operation), "Empty pump replayed work");
}
/** @brief Closing unstarted work completes without needing the owning thread to pump, preventing shutdown dependency cycles. */
void CloseBeforePump() {
    using namespace helen::script;
    OwnerThreadHandoff queue;
    tests::OwnerThreadFixtureOperation operation;
    std::exception_ptr failure;
    std::jthread supervisor([&] {
        try {
            queue.BindSubmitter();
            Require(queue.TrySubmit(NativeEventPacket(31, 1, 1, std::array<double, 1>{42}), std::array<double, 1>{42}) == NativeSubmitStatus::Accepted, "Pending-close submission failed");
            queue.Close();
            Complete(queue, 1, OwnerThreadOutcome::Cancelled);
            Require(!queue.TakeCompletion(), "Close duplicated its completion");
        } catch (...) { failure = std::current_exception(); }
    });
    supervisor.join();
    if (failure) { std::rethrow_exception(failure); }
    Require(!queue.Pump(1, operation) && operation.Calls == 0, "Closed pending work reached native execution");
}
}
/** @brief Runs two-thread handoff tests with native crash dialogs suppressed. */
int main() {
    SetErrorMode(0x8003);
    try {
        for (unsigned iteration = 0; iteration < 100; ++iteration) { Run(); CloseBeforePump(); }
        std::cout << "OWNER_THREAD_HANDOFF_PASS 100 repetitions\n";
        return 0;
    }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
