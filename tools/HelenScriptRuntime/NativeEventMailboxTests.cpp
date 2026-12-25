#include "NativeEventMailbox.h"
#include <windows.h>
#include <array>
#include <cstdio>
#include <exception>
#include <limits>
#include <stdexcept>
#include <thread>

namespace {
/** @brief Exercises real fixed queues and their two thread roles, with waits confined to the test harness. */
class NativeEventMailboxTests final {
public:
    /** @brief Reports the exact violated queue/lifetime invariant. */
    static void Require(bool condition, const char* message) {
        if (!condition) { throw std::runtime_error(message); }
    }
    /** @brief Fills the complete outstanding budget before any supervisor is running, proving submission never waits for it. */
    static void Capacity() {
        helen::script::NativeEventMailbox mailbox;
        std::uint64_t ticket = 999;
        for (unsigned index=0; index<16; ++index) {
            std::array<double,1> input{static_cast<double>(index)};
            Require(mailbox.TrySubmit(9,input,ticket) == helen::script::NativeSubmitStatus::Accepted && ticket == index+1,
                "Bounded submission failed or native ticket changed");
            input[0] = -1;
        }
        Require(mailbox.TrySubmit(9,{},ticket) == helen::script::NativeSubmitStatus::Busy && ticket == 16,
            "Outstanding queue limit exceeded or rejected output changed");
        std::exception_ptr failure;
        std::thread supervisor([&mailbox,&failure]() {
            try {
                mailbox.BindSupervisor();
                for (unsigned index=0; index<16; ++index) {
                    const auto request = mailbox.TakeRequest();
                    Require(request.has_value() && request->EventId == 9 && request->Ticket == index+1 && request->Generation == 1 &&
                        request->Values().size() == 1 && request->Values()[0] == index,"Queued request lost copied data, FIFO or metadata");
                    if (index==0) {
                        bool rejected=false;
                        try { (void)mailbox.TakeRequest(); } catch (const std::logic_error&) { rejected=true; }
                        Require(rejected,"Overlapping supervisor take accepted");
                    }
                    const std::array<double,1> response{request->Values()[0]+100};
                    Require(mailbox.Publish(response),"Current proposal was not published");
                }
                Require(!mailbox.TakeRequest().has_value(),"Queue invented a request");
            } catch (...) { failure=std::current_exception(); }
        });
        supervisor.join();
        if (failure) { std::rethrow_exception(failure); }
        Require(mailbox.HasOutstanding(), "Exclusive admission lost unread current-generation completions");
        Require(mailbox.TrySubmit(9,{},ticket) == helen::script::NativeSubmitStatus::Busy,"Moving requests to completions incorrectly released capacity");
        for (unsigned index=0; index<16; ++index) {
            const auto response=mailbox.TakeCompletion();
            Require(response.has_value() && response->Ticket==index+1 && response->Values()[0]==index+100,"Proposal correlation/FIFO failed");
        }
        Require(!mailbox.TakeCompletion().has_value(),"Completion returned twice");
        Require(mailbox.TrySubmit(9,{},ticket) == helen::script::NativeSubmitStatus::Accepted && ticket==17,"Consumed capacity was not reclaimed");
        mailbox.Close();
        Require(WaitForSingleObject(mailbox.StopEvent(),0)==WAIT_OBJECT_0,"Close did not signal supervisor stop");
        Require(mailbox.TrySubmit(9,{},ticket)==helen::script::NativeSubmitStatus::Closed,"Closed mailbox accepted work");
    }
    /** @brief Revokes work queued before supervisor execution and work already returned but unread by the game. */
    static void Generations() {
        for (unsigned stage=0; stage<2; ++stage) {
            helen::script::NativeEventMailbox mailbox;
            const std::array<double,1> input{4};
            std::uint64_t ticket;
            Require(mailbox.TrySubmit(9,input,ticket)==helen::script::NativeSubmitStatus::Accepted,"Generation fixture submission failed");
            if (stage==0) { Require(mailbox.AdvanceGeneration()==2,"Context generation did not advance"); }
            std::exception_ptr failure;
            std::thread supervisor([&mailbox,&failure,stage]() {
                try {
                    mailbox.BindSupervisor();
                    const auto request=mailbox.TakeRequest();
                    if (stage==0) { Require(!request.has_value(),"Revoked queued request reached supervisor"); }
                    else { Require(request.has_value() && mailbox.Publish(request->Values()),"Current generation publication failed"); }
                } catch (...) { failure=std::current_exception(); }
            });
            supervisor.join();
            if (failure) { std::rethrow_exception(failure); }
            if (stage==1) { mailbox.AdvanceGeneration(); }
            Require(!mailbox.HasOutstanding(), "Exclusive admission retained already revoked completion capacity");
            Require(!mailbox.TakeCompletion().has_value(),"Revoked completion escaped to game thread");
            for (unsigned index=0; index<16; ++index) {
                Require(mailbox.TrySubmit(9,input,ticket)==helen::script::NativeSubmitStatus::Accepted,"Cancelled request leaked outstanding capacity");
            }
        }
    }
    /** @brief Rejects malformed values and wrong-thread access without consuming a valid ticket or waiting. */
    static void Rejections() {
        helen::script::NativeEventMailbox mailbox;
        std::uint64_t ticket=77;
        for (double value : {std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()}) {
            const std::array<double,1> input{value};
            Require(mailbox.TrySubmit(9,input,ticket)==helen::script::NativeSubmitStatus::Invalid && ticket==77,"Invalid numeric event admitted");
        }
        Require(mailbox.TrySubmit(0,{},ticket)==helen::script::NativeSubmitStatus::Invalid,"Zero event ID admitted");
        const std::array<double,65> tooMany{};
        Require(mailbox.TrySubmit(9,tooMany,ticket)==helen::script::NativeSubmitStatus::Invalid,"Oversized event admitted");
        std::exception_ptr failure;
        std::thread supervisor([&mailbox,&failure]() {
            try {
                std::uint64_t foreignTicket=0;
                Require(mailbox.TrySubmit(9,{},foreignTicket)==helen::script::NativeSubmitStatus::WrongThread,"Foreign producer admitted");
                mailbox.BindSupervisor();
                bool rejected=false;
                try { (void)mailbox.TakeCompletion(); } catch (const std::logic_error&) { rejected=true; }
                Require(rejected,"Supervisor accessed game completion consumer");
                rejected=false;
                try { (void)mailbox.Publish({}); } catch (const std::logic_error&) { rejected=true; }
                Require(rejected,"Unsolicited completion published");
            } catch (...) { failure=std::current_exception(); }
        });
        supervisor.join();
        if (failure) { std::rethrow_exception(failure); }
    }
    /** @brief Changes native context while a supervisor owns the request; the old result must release capacity without publication. */
    static void ActiveRevocation() {
        helen::script::NativeEventMailbox mailbox;
        helen::sandbox::NativeHandle entered(CreateEventW(nullptr,TRUE,FALSE,nullptr));
        helen::sandbox::NativeHandle resume(CreateEventW(nullptr,TRUE,FALSE,nullptr));
        Require(entered.Get() && resume.Get(),"Revocation fixture events unavailable");
        std::uint64_t ticket;
        const std::array<double,1> input{4};
        Require(mailbox.TrySubmit(9,input,ticket)==helen::script::NativeSubmitStatus::Accepted,"Active revocation submission failed");
        std::exception_ptr failure;
        std::jthread supervisor([&]() {
            try {
                mailbox.BindSupervisor();
                const auto request=mailbox.TakeRequest();
                Require(request.has_value(),"Active request missing");
                bool rejected = false;
                try { mailbox.DiscardRevoked(); } catch (const std::logic_error&) { rejected = true; }
                Require(rejected, "Current work was silently discarded");
                Require(SetEvent(entered.Get())!=FALSE,"Fixture active notification failed");
                Require(WaitForSingleObject(resume.Get(),3000)==WAIT_OBJECT_0,"Fixture revocation handshake timed out");
                mailbox.DiscardRevoked();
                Require(!mailbox.TakeRequest(), "Discarded request remained active or was replayed");
                rejected = false;
                try { mailbox.DiscardRevoked(); } catch (const std::logic_error&) { rejected = true; }
                Require(rejected, "Duplicate revocation released capacity twice");
            } catch (...) { failure=std::current_exception(); }
        });
        Require(WaitForSingleObject(entered.Get(),3000)==WAIT_OBJECT_0,"Supervisor did not take active request");
        mailbox.AdvanceGeneration();
        Require(SetEvent(resume.Get())!=FALSE,"Fixture resume failed");
        supervisor.join();
        if (failure) { std::rethrow_exception(failure); }
        Require(!mailbox.TakeCompletion().has_value(),"Active stale proposal escaped revocation");
        for (unsigned index=0; index<16; ++index) {
            Require(mailbox.TrySubmit(9,input,ticket)==helen::script::NativeSubmitStatus::Accepted,"Active cancellation leaked capacity");
        }
    }
    /** @brief Failure results retain correlation/capacity without closing the mailbox or pretending their request values were successfully applied. */
    static void FailureResults() {
        using namespace helen::script;
        NativeEventMailbox mailbox;
        std::uint64_t ticket = 0;
        for (unsigned index = 0; index < 16; ++index) {
            Require(mailbox.TrySubmit(31,std::array<double,1>{7},ticket) == NativeSubmitStatus::Accepted,
                "Failure fixture submission refused");
        }
        std::exception_ptr threadFailure;
        const auto reason = std::make_exception_ptr(std::runtime_error("native apply fixture failure"));
        std::jthread supervisor([&] {
            try {
                mailbox.BindSupervisor();
                for (unsigned index = 0; index < 16; ++index) {
                    Require(mailbox.TakeRequest().has_value(), "Failure fixture request lost");
                    if (index == 0) {
                        bool invalid = false;
                        try { (void)mailbox.PublishFailure(NativeOperationOutcome::Rejected,{}); }
                        catch (const std::invalid_argument&) { invalid = true; }
                        Require(invalid, "Failure without a cause was accepted");
                        invalid = false;
                        try { (void)mailbox.PublishFailure(NativeOperationOutcome::Succeeded,reason); }
                        catch (const std::invalid_argument&) { invalid = true; }
                        Require(invalid, "Failure was accepted with successful disposition");
                    }
                    if (index == 0) {
                        bool invalid = false;
                        try { (void)mailbox.PublishFailure(NativeOperationOutcome::Rejected,{}); }
                        catch (const std::invalid_argument&) { invalid = true; }
                        Require(invalid, "Failure without a cause was accepted");
                        invalid = false;
                        try { (void)mailbox.PublishFailure(NativeOperationOutcome::Succeeded,reason); }
                        catch (const std::invalid_argument&) { invalid = true; }
                        Require(invalid, "Failure was accepted with successful disposition");
                    }
                    if (index == 15) { Require(mailbox.Publish(std::array<double,1>{9}), "Read after failure refused"); }
                    else {
                        Require(mailbox.PublishFailure(index % 2 == 0 ? NativeOperationOutcome::Rejected : NativeOperationOutcome::Locked, reason),
                            "Current failure was discarded");
                    }
                }
            } catch (...) { threadFailure = std::current_exception(); }
        });
        supervisor.join();
        if (threadFailure) { std::rethrow_exception(threadFailure); }
        Require(!mailbox.IsClosed() && mailbox.HasOutstanding() &&
            mailbox.TrySubmit(31,{},ticket) == NativeSubmitStatus::Busy, "Failures closed mailbox or released unread capacity");
        for (unsigned index = 0; index < 16; ++index) {
            const auto completion = mailbox.TakeOutcome();
            Require(completion && completion->Packet.EventId == 31 && completion->Packet.Ticket == index + 1 &&
                completion->Packet.Generation == 1, "Failure correlation changed");
            if (index == 15) {
                Require(completion->Outcome == NativeOperationOutcome::Succeeded && !completion->Failure &&
                    completion->Packet.Count == 1 && completion->Packet.Values()[0] == 9, "Success after failure was corrupted");
            } else {
                Require(completion->Outcome == (index % 2 == 0 ? NativeOperationOutcome::Rejected : NativeOperationOutcome::Locked) &&
                    completion->Failure == reason && completion->Packet.Count == 0, "Failure fabricated values or lost cause/disposition");
            }
        }
        Require(!mailbox.HasOutstanding() && !mailbox.TakeOutcome(), "Failure consumption leaked capacity or repeated a result");
        for (unsigned index = 0; index < 16; ++index) {
            Require(mailbox.TrySubmit(31,{},ticket) == NativeSubmitStatus::Accepted, "Failure capacity was not reclaimed");
        }
    }
    /** @brief Reuses ring slots across 1,600 ordered requests on concurrent producer/supervisor threads. */
    static void Traffic() {
        helen::script::NativeEventMailbox mailbox;
        std::exception_ptr failure;
        std::jthread supervisor([&]() {
            try {
                mailbox.BindSupervisor();
                unsigned processed=0;
                while (processed<1600) {
                    Require(WaitForSingleObject(mailbox.RequestEvent(),3000)==WAIT_OBJECT_0,"Traffic supervisor notification timed out");
                    while (const auto request=mailbox.TakeRequest()) {
                        Require(request->Ticket==processed+1 && request->Values()[0]==processed,"Traffic request identity/data changed");
                        const std::array<double,1> output{request->Values()[0]*2};
                        Require(mailbox.Publish(output),"Traffic proposal unexpectedly revoked");
                        ++processed;
                    }
                }
            } catch (...) { failure=std::current_exception(); mailbox.Close(); }
        });
        for (unsigned batch=0; batch<100; ++batch) {
            for (unsigned index=0; index<16; ++index) {
                std::uint64_t ticket;
                const std::array<double,1> input{static_cast<double>(batch*16+index)};
                Require(mailbox.TrySubmit(9,input,ticket)==helen::script::NativeSubmitStatus::Accepted,"Traffic submission lost capacity");
            }
            unsigned received=0;
            while (received<16) {
                const auto result=mailbox.TakeCompletion();
                if (result.has_value()) {
                    const unsigned expected=batch*16+received;
                    Require(result->Ticket==expected+1 && result->Values()[0]==expected*2,"Traffic completion lost FIFO or payload");
                    ++received;
                } else {
                    const HANDLE events[]{mailbox.CompletionEvent(),mailbox.StopEvent()};
                    Require(WaitForMultipleObjects(2,events,FALSE,3000)==WAIT_OBJECT_0,"Traffic completion timed out or supervisor failed");
                }
            }
        }
        supervisor.join();
        if (failure) { std::rethrow_exception(failure); }
    }
};
}
/** @brief Runs bounded mailbox tests with no game launch and console-only crash/error reporting. */
int main() {
    SetErrorMode(0x8003);
    try {
        NativeEventMailboxTests::Capacity(); NativeEventMailboxTests::Generations(); NativeEventMailboxTests::Rejections();
        NativeEventMailboxTests::ActiveRevocation(); NativeEventMailboxTests::Traffic(); NativeEventMailboxTests::FailureResults();
        std::puts("{\"suite\":\"NativeEventMailbox\",\"outcome\":\"Pass\"}"); return 0;
    } catch (const std::exception& error) { std::fprintf(stderr,"NATIVE_MAILBOX_FAILURE: %s\n",error.what()); return 1; }
}
