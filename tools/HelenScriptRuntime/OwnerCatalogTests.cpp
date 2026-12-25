#include "ApprovedOwnerTransaction.h"
#include "CatalogTransactionFixture.h"
#include "NativeOperationFailure.h"
#include <array>
#include <chrono>
#include <semaphore>
#include <iostream>
#include <limits>
#include <thread>

namespace {
/** @brief Keeps Release test assertions active. */
void Require(bool value) { if (!value) { throw std::runtime_error("Catalog contract failed"); } }
/** @brief Requires a prohibited read/capture to fail without accepting a default value. */
template<class Action> void Reject(Action action) {
    bool rejected=false;
    try { action(); } catch (const std::exception&) { rejected=true; }
    Require(rejected);
}
}
/** @brief Exercises native ownership and immutable snapshot semantics without a worker, game or device. */
int main() {
    SetErrorMode(0x8003);
    try {
        using namespace helen::script;
        NativeEventMailbox source;
        auto fixture=std::make_unique<tests::CatalogTransactionFixture>();
        auto& facts=*fixture;
        auto owner=ApprovedOwnerTransaction::CreateCatalogReadable("fixture","retail","graphics.apply",source,std::move(fixture));
        Reject([&] { owner->ReadCatalogValue(0,0); });
        Reject([&] { owner->RequireCatalog(1); });
        Require(owner->CaptureCatalog(0)==4);
        Require(owner->ReadCatalogValue(0,0)==1280 && owner->ReadCatalogValue(0,3)==1080);
        Reject([&] { owner->ReadCatalogValue(0,4); });
        facts.Values={640,480};
        Require(owner->ReadCatalogValue(0,0)==1280 && facts.Captures==1);
        Require(owner->CaptureCatalog(0)==2 && owner->ReadCatalogValue(0,0)==640);
        facts.FailCapture=true;
        Reject([&] { owner->CaptureCatalog(0); });
        Reject([&] { owner->ReadCatalogValue(0,0); });
        Require(owner->ReadField(0)==10);
        facts.FailCapture=false;
        facts.Values={std::numeric_limits<double>::infinity()};
        Reject([&] { owner->CaptureCatalog(0); });
        facts.Values.assign(131073,1);
        Reject([&] { owner->CaptureCatalog(0); });
        facts.Values.clear();
        Require(owner->CaptureCatalog(0)==0);
        Reject([&] { owner->ReadCatalogValue(0,0); });
        facts.Values={1}; owner->CaptureCatalog(0);
        source.AdvanceGeneration();
        Reject([&] { owner->ReadCatalogValue(0,0); });
        facts.Values={2};
        Require(owner->CaptureCatalog(0)==1 && owner->ReadCatalogValue(0,0)==2);
        NativeEventMailbox closingSource;
        auto closing=ApprovedOwnerTransaction::CreateCatalogReadable("fixture","retail","closing",closingSource,std::make_unique<tests::CatalogTransactionFixture>());
        closing->CaptureCatalog(0);
        closingSource.Close();
        Reject([&] { closing->ReadCatalogValue(0,0); });
        Reject([&] { closing->CaptureCatalog(0); });
        std::thread foreign([&] {
            Reject([&] { owner->CaptureCatalog(0); });
            Reject([&] { owner->ReadCatalogValue(0,0); });
        });
        foreign.join();
        auto ordinary=ApprovedOwnerTransaction::CreateReadable("fixture","retail","plain",source,std::make_unique<tests::OwnerTransactionFixture>());
        Reject([&] { ordinary->RequireCatalog(0); });
        facts.State.FailurePhase=2;
        std::uint64_t ticket=0;
        Require(source.TrySubmit(31,std::array<double,1>{10},ticket)==NativeSubmitStatus::Accepted);
        std::exception_ptr failure;
        bool locked=false;
        std::binary_semaphore finished{0};
        std::jthread supervisor([&] {
            try {
                source.BindSupervisor();
                owner->BindWorkerLifetime(source.StopEvent());
                const auto request=source.TakeRequest();
                Require(request.has_value());
                owner->Begin(*request);
                try { owner->Apply(*request,std::array<double,1>{20}); }
                catch (const NativeOperationFailure& error) { locked=error.Outcome==NativeOperationOutcome::Locked; }
            } catch (...) { failure=std::current_exception(); }
            finished.release();
        });
        const bool queued=WaitForSingleObject(owner->RequestEvent(),5000)==WAIT_OBJECT_0;
        if (queued) { owner->Pump(); } else { source.Close(); }
        const bool ended=finished.try_acquire_for(std::chrono::seconds(5));
        if (!ended) { source.Close(); }
        supervisor.join();
        if (failure) { std::rethrow_exception(failure); }
        Require(queued && ended && locked);
        const unsigned captures=facts.Captures;
        Reject([&] { owner->CaptureCatalog(0); });
        Reject([&] { owner->ReadCatalogValue(0,0); });
        Require(facts.Captures==captures);
        std::cout << "OWNER_CATALOG_PASS\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
