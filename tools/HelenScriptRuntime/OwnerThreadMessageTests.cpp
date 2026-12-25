#include "OwnerThreadMessage.h"
#include "OwnerThreadFixtureOperation.h"
#include "FailingOwnerNotification.h"
#include <iostream>
#include <thread>
#include <source_location>

namespace {
/** @brief Keeps scheduling checks active in optimized native test builds. */
void Require(bool value,const std::source_location location=std::source_location::current()) {
    if (!value) { throw std::runtime_error("Owner message fixture failed at line "+std::to_string(location.line())); }
}
/** @brief Dispatches one actual posted native message, with a bounded fixture-only wait rather than a production timer. */
void Dispatch() {
    const ULONGLONG deadline=GetTickCount64()+5000;
    for (;;) {
        const ULONGLONG now=GetTickCount64();
        Require(now<deadline);
        Require(MsgWaitForMultipleObjectsEx(0,nullptr,static_cast<DWORD>(deadline-now),QS_POSTMESSAGE,MWMO_INPUTAVAILABLE)==WAIT_OBJECT_0);
        MSG message{};
        if (PeekMessageW(&message,nullptr,0,0,PM_REMOVE)) { DispatchMessageW(&message); return; }
    }
}
/** @brief A real submitting thread queues copied data, then leaves all execution to the owner's Windows dispatch boundary. */
void Run(double proposed,bool cancel,bool shutdown) {
    std::cout<<"MESSAGE_CASE "<<proposed<<' '<<cancel<<' '<<shutdown<<'\n';
    using namespace helen::script;
    NativeEventMailbox source;
    OwnerThreadHandoff handoff;
    tests::OwnerThreadFixtureOperation operation;
    OwnerThreadMessage dispatcher(source,handoff,operation);
    bool duplicate=false;
    try { handoff.BindNotification(dispatcher); } catch (const std::logic_error&) { duplicate=true; }
    Require(duplicate);
    std::exception_ptr failure;
    std::jthread submitter([&] {
        try {
            handoff.BindSubmitter();
            Require(handoff.TrySubmit(NativeEventPacket(31,1,1,std::array<double,1>{4}),std::array<double,1>{proposed})==NativeSubmitStatus::Accepted);
            Require(WaitForSingleObject(handoff.CompletionEvent(),5000)==WAIT_OBJECT_0);
            const auto result=handoff.TakeCompletion();
            Require(result.has_value());
            if (cancel || shutdown) { Require(result->Outcome==OwnerThreadOutcome::Cancelled && !result->Publication); }
            else if (proposed==99) {
                Require(result->Outcome==OwnerThreadOutcome::Failed && result->Failure && !result->Publication);
                bool preserved=false;
                try { std::rethrow_exception(result->Failure); }
                catch (const std::runtime_error& error) { preserved=std::string(error.what())=="fixture operation failure"; }
                Require(preserved);
            } else { Require(result->Outcome==OwnerThreadOutcome::Applied && result->Publication && result->Publication->Values()[0]==proposed+1); }
        } catch (...) { failure=std::current_exception(); }
    });
    Require(WaitForSingleObject(handoff.RequestEvent(),5000)==WAIT_OBJECT_0 && operation.Calls==0);
    if (cancel) { (void)source.AdvanceGeneration(); }
    if (shutdown) { source.Close(); handoff.Close(); }
    else { Dispatch(); }
    submitter.join();
    if (failure) { std::rethrow_exception(failure); }
    if (cancel || shutdown) { Require(operation.Calls==0); }
    else { Require(operation.Calls==1 && operation.OriginalValue==4 && operation.Value==proposed); }
    if (shutdown) { return; }
    dispatcher.Notify();
    Dispatch();
    Require(operation.Calls==(cancel ? 0u : 1u));
}
/** @brief A failed delivery closes Pending work and preserves its original exception instead of orphaning an executable request. */
void NotificationFailure() {
    using namespace helen::script;
    OwnerThreadHandoff handoff;
    tests::FailingOwnerNotification notification;
    tests::OwnerThreadFixtureOperation operation;
    handoff.BindNotification(notification);
    std::exception_ptr failure;
    std::jthread submitter([&] {
        try {
            handoff.BindSubmitter();
            bool preserved=false;
            try { (void)handoff.TrySubmit(NativeEventPacket(31,1,1,std::array<double,1>{4}),std::array<double,1>{20}); }
            catch (const std::runtime_error& error) { preserved=std::string(error.what())=="fixture notification failure"; }
            Require(preserved);
            const auto result=handoff.TakeCompletion();
            Require(result && result->Outcome==OwnerThreadOutcome::Cancelled && !result->Publication);
            Require(handoff.TrySubmit(NativeEventPacket(31,2,1,std::array<double,1>{4}),std::array<double,1>{20})==NativeSubmitStatus::Closed);
        } catch (...) { failure=std::current_exception(); }
    });
    submitter.join();
    if (failure) { std::rethrow_exception(failure); }
    Require(!handoff.Pump(1,operation) && operation.Calls==0);
}
}
/** @brief Runs only a private message window and fixture memory; suppresses native failure dialogs. */
int main() {
    SetErrorMode(0x8003);
    try {
        Run(20,false,false);
        Run(99,false,false);
        Run(20,true,false);
        Run(20,false,true);
        Run(30,false,false);
        NotificationFailure();
        std::cout<<"OWNER_THREAD_MESSAGE_PASS\n"; return 0;
    }
    catch (const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
