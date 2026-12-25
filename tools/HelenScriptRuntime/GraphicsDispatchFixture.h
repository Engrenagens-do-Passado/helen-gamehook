#pragma once
#include "ApprovedOwnerTransaction.h"
#include "NativeHandle.h"
#include <algorithm>
#include <array>
#include <thread>
#if defined(HELEN_TEST_GRAPHICS_WORKER)
#include "GraphicsWorkerDispatchFixture.h"
#endif

namespace helen::script {
/** @brief Drives a real owned graphics graph across the production supervisor/owner boundary with literal native proposals. */
class GraphicsDispatchFixture final {
public:
    /** @brief Applies and restores actual display state through message dispatch; joins the submitter before releasing the registration. */
    static void Run(std::unique_ptr<ReadableOwnerThreadTransaction> transaction) {
        NativeEventMailbox mailbox;
        auto ownedRegistration=ApprovedOwnerTransaction::CreateReadable("fixture","retail","graphics.apply",mailbox,std::move(transaction));
        auto& registration=*ownedRegistration;
        if (registration.ReadField(3)!=64) { throw std::runtime_error("Approved graphics read lost its initial width"); }
        bool invalidField=false;
        try { registration.RequireReadField(7); } catch (const std::invalid_argument&) { invalidField=true; }
        if (!invalidField) { throw std::runtime_error("Approved graphics reader widened its field authority"); }
        registration.EnableMessageDispatch();
#if defined(HELEN_TEST_GRAPHICS_WORKER)
        const LiveNumberConstraint number(0,2147483647,true);
        const LiveEventContract contract(31,std::vector<LiveNumberConstraint>(14,number),std::vector<LiveNumberConstraint>(8,number));
        GraphicsWorkerDispatchFixture::Run(mailbox,registration,contract,ExchangeBoth);
#else
        std::exception_ptr failure;
        std::thread submitter([&] {
            try { Supervise(mailbox,registration); }
            catch (...) { failure=std::current_exception(); mailbox.Close(); }
        });
        try {
            ExchangeBoth(mailbox);
        } catch (...) {
            mailbox.Close();
            submitter.join();
            if (failure) { std::rethrow_exception(failure); }
            throw;
        }
        submitter.join();
        if (failure) { std::rethrow_exception(failure); }
#endif
    }
private:
    /** @brief Shared literal success/restore expectations apply equally to native transport and the isolated worker. */
    static void ExchangeBoth(NativeEventMailbox& mailbox) {
        Exchange(mailbox,std::array<double,14>{63,0,0,1,64,64,1,0,1,1,73,64,2,1},
            std::array<double,7>{0,1,1,73,64,2,1},1);
        Exchange(mailbox,std::array<double,14>{63,0,1,1,73,64,2,0,0,1,64,64,1,1},
            std::array<double,7>{0,0,1,64,64,1,1},2);
    }
    /** @brief Emulates only proposal transport, keeping all native application, verification and scheduling in production classes. */
    static void Supervise(NativeEventMailbox& mailbox,ApprovedOwnerTransaction& registration) {
        mailbox.BindSupervisor();
        // Own a real process handle, not the pseudo-handle that the production boundary correctly rejects.
        HANDLE process=nullptr;
        if (!DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),GetCurrentProcess(),&process,SYNCHRONIZE,FALSE,0)) {
            throw std::runtime_error("Cannot retain native fixture process lifetime");
        }
        sandbox::NativeHandle lifetime(process);
        registration.BindWorkerLifetime(lifetime.Get());
        const std::array<std::array<double,8>,2> proposals{{{42,0,1,1,73,64,2,1},{42,0,0,1,64,64,1,1}}};
        for (const auto& proposal : proposals) {
            const HANDLE signals[]{mailbox.RequestEvent(),mailbox.StopEvent()};
            if (WaitForMultipleObjects(2,signals,FALSE,5000)!=WAIT_OBJECT_0) {
                throw std::runtime_error("Graphics dispatch request did not arrive");
            }
            const auto request=mailbox.TakeRequest();
            if (!request) { throw std::runtime_error("Graphics dispatch request was revoked"); }
            registration.Begin(*request);
            const auto result=registration.Apply(*request,proposal);
            if (!result || result->Ticket!=request->Ticket || result->Generation!=request->Generation || result->EventId!=31 ||
                !mailbox.Publish(result->Values())) {
                throw std::runtime_error("Graphics dispatch did not publish the correlated native state");
            }
        }
    }
public:
    /** @brief Submits one immutable baseline/draft and checks actual normalized values, not the supplied proposal payload. */
    static void Exchange(NativeEventMailbox& mailbox,std::span<const double> request,std::span<const double> expected,std::uint64_t expectedTicket) {
        std::uint64_t ticket=0;
        if (mailbox.TrySubmit(31,request,ticket)!=NativeSubmitStatus::Accepted || ticket!=expectedTicket) {
            throw std::runtime_error("Graphics dispatch submission failed");
        }
        const ULONGLONG deadline=GetTickCount64()+5000;
        for (;;) {
            const ULONGLONG now=GetTickCount64();
            if (now>=deadline) { throw std::runtime_error("Graphics native completion timed out"); }
            const HANDLE signals[]{mailbox.CompletionEvent(),mailbox.StopEvent()};
            const DWORD result=MsgWaitForMultipleObjects(2,signals,FALSE,static_cast<DWORD>(deadline-now),QS_ALLINPUT);
            if (result==WAIT_OBJECT_0) { break; }
            if (result!=WAIT_OBJECT_0+2) { throw std::runtime_error("Graphics native completion stopped"); }
            MSG message;
            while (PeekMessageW(&message,nullptr,0,0,PM_REMOVE)) {
                TranslateMessage(&message);
                DispatchMessageW(&message);
            }
        }
        const auto completion=mailbox.TakeCompletion();
        if (!completion || completion->EventId!=31 || completion->Ticket!=ticket || completion->Generation!=1 ||
            !std::ranges::equal(completion->Values(),expected)) {
            throw std::runtime_error("Graphics dispatch returned an unverified state or wrong request identity");
        }
    }
};
}
