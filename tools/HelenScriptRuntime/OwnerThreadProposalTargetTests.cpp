#include "OwnerThreadProposalTarget.h"
#include "OwnerThreadFixtureOperation.h"
#include "OwnerThreadExitFixture.h"
#include "LiveProposalRouter.h"
#include <array>
#include <chrono>
#include <iostream>
#include <semaphore>
#include <thread>

namespace {
/** @brief Keeps release-build checks active for actual native mailbox and handoff behavior. */
void Require(bool condition, const char* message) {
    if (!condition) { throw std::runtime_error(message); }
}
/** @brief Exercises apply, generation cancellation, shutdown and native failure through the real supervisor adapter. */
void Run(unsigned mode) {
    using namespace helen::script;
    NativeEventMailbox mailbox;
    OwnerThreadHandoff handoff;
    OwnerThreadProposalTarget ownerTarget(mailbox, handoff);
    LiveProposalRouter target({{31, ownerTarget}});
    tests::OwnerThreadFixtureOperation operation;
    helen::sandbox::NativeHandle alive(CreateEventW(nullptr, TRUE, FALSE, nullptr));
    Require(alive.Get() != nullptr, "Worker-lifetime fixture event creation failed");
    std::optional<tests::OwnerThreadExitFixture> child;
    if (mode == 5 || mode == 6) { child.emplace(); }
    std::uint64_t ticket = 0;
    Require(mailbox.TrySubmit(31, std::array<double, 1>{123}, ticket) == NativeSubmitStatus::Accepted, "Source submission failed");
    std::binary_semaphore finished{0};
    std::exception_ptr failure;
    bool nativeFailure = false;
    std::jthread supervisor([&] {
        try {
            mailbox.BindSupervisor();
            target.BindWorkerLifetime(child ? child->Handle() : alive.Get());
            const auto request = mailbox.TakeRequest();
            Require(request.has_value(), "Source request missing");
            target.Begin(*request);
            const std::array<double, 1> proposal{mode == 3 ? 99.0 : (mode == 6 ? 88.0 : 42.0)};
            try {
                const auto publication = target.Apply(*request, proposal);
                if (publication) { (void)mailbox.Publish(publication->Values()); }
            } catch (const std::runtime_error& error) {
                if ((mode == 3 && std::string(error.what()) == "fixture operation failure") ||
                    (mode == 4 && std::string(error.what()) == "Owner operation cancelled while its source request remained active") ||
                    ((mode == 5 || mode == 6) && std::string(error.what()) == "Live worker exited during owner-thread operation")) { nativeFailure = true; }
                else { throw; }
            }
        } catch (...) { failure = std::current_exception(); }
        finished.release();
    });
    const DWORD requested = WaitForSingleObject(handoff.RequestEvent(), 5000);
    if (requested != WAIT_OBJECT_0) { mailbox.Close(); }
    Require(requested == WAIT_OBJECT_0, "Owner request was not published");
    Require(!mailbox.TakeCompletion(), "Proposal acknowledged before owner execution");
    if (mode == 1) { mailbox.AdvanceGeneration(); }
    else if (mode == 2) { mailbox.Close(); }
    else if (mode == 4) { handoff.Close(); }
    else if (mode == 5) { child->Exit(); }
    else if (mode == 6) {
        std::exception_ptr exitFailure;
        std::jthread exitObserver([&] {
            try {
                Require(operation.Started.try_acquire_for(std::chrono::seconds(5)), "Running exit operation never started");
                child->Exit();
            } catch (...) { exitFailure = std::current_exception(); }
            operation.Finish.release();
        });
        Require(handoff.Pump(mailbox.Generation(), operation), "Running exit request was not pumped");
        exitObserver.join();
        if (exitFailure) { std::rethrow_exception(exitFailure); }
    }
    else { Require(handoff.Pump(mailbox.Generation(), operation), "Owner did not consume request"); }
    const bool stopped = finished.try_acquire_for(std::chrono::seconds(5));
    if (!stopped) { mailbox.Close(); handoff.Close(); }
    Require(stopped, "Adapter did not drain cancellation without an owner frame");
    supervisor.join();
    if (failure) { std::rethrow_exception(failure); }
    const auto completion = mailbox.TakeCompletion();
    if (mode == 0) {
        Require(completion && completion->Ticket == ticket && completion->Values()[0] == 43, "Outer completion lost verified native values");
        Require(operation.Calls == 1 && operation.OriginalValue == 123 && operation.Value == 42, "Original input and proposed value were not retained separately");
    } else if (mode == 3 || mode == 4 || mode == 5 || mode == 6) {
        Require(nativeFailure && !completion && operation.Calls == (mode == 3 || mode == 6 ? 1U : 0U), "Native failure became an applied completion");
    } else {
        Require(!completion && operation.Calls == 0 && !handoff.Pump(mailbox.Generation(), operation), "Revoked work executed or acknowledged");
    }
}
/** @brief Rejects altered native identity or baseline before queue publication, even when the proposed result is numerically valid. */
void RejectMismatches() {
    using namespace helen::script;
    NativeEventMailbox mailbox;
    OwnerThreadHandoff handoff;
    OwnerThreadProposalTarget ownerTarget(mailbox, handoff);
    LiveProposalRouter target({{31, ownerTarget}});
    helen::sandbox::NativeHandle alive(CreateEventW(nullptr, TRUE, FALSE, nullptr));
    Require(alive.Get() != nullptr, "Mismatch lifetime event creation failed");
    std::uint64_t ticket = 0;
    Require(mailbox.TrySubmit(31, std::array<double, 1>{123}, ticket) == NativeSubmitStatus::Accepted, "Mismatch source submission failed");
    std::exception_ptr failure;
    std::jthread supervisor([&] {
        try {
            mailbox.BindSupervisor();
            target.BindWorkerLifetime(alive.Get());
            const auto request = mailbox.TakeRequest();
            Require(request.has_value(), "Mismatch source request missing");
            const std::array<NativeEventPacket, 4> wrong{
                NativeEventPacket(32, ticket, 1, std::array<double, 1>{123}),
                NativeEventPacket(31, ticket + 1, 1, std::array<double, 1>{123}),
                NativeEventPacket(31, ticket, 2, std::array<double, 1>{123}),
                NativeEventPacket(31, ticket, 1, std::array<double, 1>{456})};
            for (const auto& changed : wrong) {
                target.Begin(*request);
                bool rejected = false;
                try { target.Apply(changed, std::array<double, 1>{42}); }
                catch (const std::invalid_argument&) { rejected = true; }
                Require(rejected, "Changed native request reached owner execution");
                Require(WaitForSingleObject(handoff.RequestEvent(), 0) == WAIT_TIMEOUT, "Rejected request was queued");
            }
        } catch (...) { failure = std::current_exception(); }
    });
    supervisor.join();
    if (failure) { std::rethrow_exception(failure); }
    Require(!mailbox.TakeCompletion(), "Rejected proposal produced a completion");
}
}
/** @brief Uses real native synchronization while leaving all installed runtime targets unchanged. */
int main(int argc, char** argv) {
    SetErrorMode(0x8003);
    try {
        if (argc == 2 && std::string_view(argv[1]) == "--worker-exit-fixture") { return 0; }
        Require(argc == 1, "Unknown fixture arguments");
        for (unsigned iteration = 0; iteration < 50; ++iteration) {
            for (unsigned mode = 0; mode < 7; ++mode) { Run(mode); }
            RejectMismatches();
        }
        std::cout << "OWNER_THREAD_PROPOSAL_TARGET_PASS 50 repetitions\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
