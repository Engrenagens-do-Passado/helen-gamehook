#include "LiveWorkerSupervisor.h"
#include "PreparedLiveHost.h"
#include "LiveProposalTarget.h"
#include "LiveWorkerInitialization.h"
#include "NativeOperationFailure.h"
#include <stdexcept>
#include <system_error>
#include <utility>

namespace helen::script {
LiveWorkerSupervisor::LiveWorkerSupervisor(NativeEventMailbox& mailbox,const PinnedWorkerImage& image,LiveWorkerPrincipal principal,
    std::vector<LiveEventContract> contracts, LiveProposalTarget* target, LiveWorkerInitialization* initialization)
    : Owner(GetCurrentThreadId()),Mailbox(mailbox),Image(image),Principal(std::move(principal)),
    Contracts(std::move(contracts)),Target(target),Initialization(initialization),Started(CreateStartedEvent()) {
    static_assert(std::atomic<LiveSupervisorState>::is_always_lock_free);
#ifdef HELEN_PROTON_WORKER
    if (Principal.size()!=64 || Principal.find_first_not_of("0123456789ABCDEF")!=std::string::npos) {
        throw std::invalid_argument("Expected a pinned Linux worker digest");
    }
#else
    if (Principal==nullptr || !IsValidSid(Principal)) { throw std::invalid_argument("Live supervisor requires an existing container SID"); }
#endif
}
LiveWorkerSupervisor::~LiveWorkerSupervisor() {
    if (Thread.joinable()) {
        Mailbox.Close();
        Thread.join();
    }
}
HANDLE LiveWorkerSupervisor::CreateStartedEvent() {
    HANDLE event=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    if (!event) { throw std::system_error(GetLastError(),std::system_category(),"Create supervisor startup event"); }
    return event;
}
void LiveWorkerSupervisor::RequireOwner() const {
    if (GetCurrentThreadId()!=Owner) { throw std::logic_error("Supervisor startup/shutdown requires its owner thread"); }
}
void LiveWorkerSupervisor::Start(std::string_view source) {
    RequireOwner();
    if (State()!=LiveSupervisorState::Created) { throw std::logic_error("Live supervisor start is one-shot"); }
    Status.store(LiveSupervisorState::Starting,std::memory_order_release);
    try { Thread=std::thread(&LiveWorkerSupervisor::Run,this,std::string(source)); }
    catch (...) {
        Failure=std::current_exception();
        FailureText="Live supervisor thread creation failed";
        Status.store(LiveSupervisorState::Failed,std::memory_order_release);
        Mailbox.Close();
        throw;
    }
    if (WaitForSingleObject(Started.Get(),15000)!=WAIT_OBJECT_0) {
        Mailbox.Close();
        Thread.join();
        throw std::runtime_error("Live supervisor startup notification deadline expired");
    }
    if (State()!=LiveSupervisorState::Ready) {
        Thread.join();
        if (Failure) { std::rethrow_exception(Failure); }
        throw std::runtime_error("Live supervisor did not reach ready state");
    }
}
void LiveWorkerSupervisor::Stop() {
    RequireOwner();
    Mailbox.Close();
    if (Thread.joinable()) { Thread.join(); }
    if (Failure) { std::rethrow_exception(Failure); }
    Status.store(LiveSupervisorState::Stopped,std::memory_order_release);
}
LiveSupervisorState LiveWorkerSupervisor::State() const noexcept { return Status.load(std::memory_order_acquire); }
std::string_view LiveWorkerSupervisor::FailureMessage() const noexcept {
    return State()==LiveSupervisorState::Failed ? std::string_view(FailureText) : std::string_view{};
}
void LiveWorkerSupervisor::Run(std::string source) noexcept {
    try {
        Mailbox.BindSupervisor();
        PreparedLiveHost host(Image,Principal,Contracts);
        host.Initialize(source);
        if (Target) { Target->BindWorkerLifetime(host.WorkerExitEvent()); }
        if (Initialization) { Initialization->Initialize(host); }
        Status.store(LiveSupervisorState::Ready,std::memory_order_release);
        if (!SetEvent(Started.Get())) { throw std::system_error(GetLastError(),std::system_category(),"Signal supervisor startup"); }
        const HANDLE events[]{Mailbox.StopEvent(),host.WorkerExitEvent(),Mailbox.RequestEvent()};
        for (;;) {
            const DWORD event=WaitForMultipleObjects(3,events,FALSE,INFINITE);
            if (event==WAIT_OBJECT_0) {
                host.Close();
                Status.store(LiveSupervisorState::Stopped,std::memory_order_release);
                return;
            } else if (event==WAIT_OBJECT_0+1) {
                throw std::runtime_error("Live worker exited while supervisor was idle");
            } else if (event!=WAIT_OBJECT_0+2) {
                throw std::system_error(GetLastError(),std::system_category(),"Wait for live supervisor event");
            }
            while (const std::optional<NativeEventPacket> request=Mailbox.TakeRequest()) {
                if (Target) { Target->Begin(*request); }
                const std::vector<double> result=host.Dispatch(request->EventId,request->Values());
                if (Target) {
                    if (Mailbox.Generation() == request->Generation && !Mailbox.IsClosed()) {
                        std::optional<NativeEventPacket> publication;
                        try {
                            const auto applied = Target->Apply(*request, result);
                            if (applied) { publication.emplace(*applied); }
                        } catch (const NativeOperationFailure& failure) {
                            Target->Cancel();
                            (void)Mailbox.PublishFailure(failure.Outcome, failure.Cause);
                            continue;
                        }
                        if (publication) {
                            if (publication->EventId != request->EventId || publication->Ticket != request->Ticket ||
                                publication->Generation != request->Generation) {
                                throw std::logic_error("Native target publication identity mismatch");
                            }
                            (void)Mailbox.Publish(publication->Values());
                        } else if (Mailbox.Generation() == request->Generation && !Mailbox.IsClosed()) {
                            throw std::logic_error("Current native operation returned no verified publication");
                        } else { Mailbox.DiscardRevoked(); }
                    } else {
                        Target->Cancel();
                        Mailbox.DiscardRevoked();
                    }
                } else { (void)Mailbox.Publish(result); }
            }
        }
    } catch (const std::exception& error) {
        Failure=std::current_exception();
        FailureText=std::string(error.what()).substr(0,4096);
    } catch (...) {
        Failure=std::current_exception();
        FailureText="Unknown native live supervisor failure";
    }
    if (Target) { Target->Cancel(); }
    Status.store(LiveSupervisorState::Failed,std::memory_order_release);
    try { Mailbox.Close(); } catch (...) { std::terminate(); }
    if (!SetEvent(Started.Get())) { std::terminate(); }
}
}
