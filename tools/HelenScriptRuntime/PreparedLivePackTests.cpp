#include "PreparedLivePack.h"
#include "OwnerTransactionFactoryFixture.h"
#include <HelenHook/PackRepository.h>
#include <HelenHook/ActivePackSetBuilder.h>
#include <HelenHook/FileWriteRouteResolver.h>
#include <HelenHook/RuntimeLayout.h>
#include <HelenHook/RuntimeValueStore.h>
#include <array>
#include <algorithm>
#include <cstring>
#include <limits>
#include <thread>
#include <iostream>
#include <stdexcept>

namespace {
/** @brief Exercises actual split-pack/profile/source loading, existing installed authority and retained worker dispatch. */
class PreparedLivePackTests final {
public:
    /** @brief Requires lifecycle/foreign-thread refusal before a prepared pump can enter any native transaction. */
    static void RejectPump(helen::script::PreparedLivePack& session) {
        bool rejected = false;
        try { (void)session.PumpOwnerTransactions(); } catch (const std::logic_error&) { rejected = true; }
        if (!rejected) { throw std::runtime_error("Prepared owner pump accepted an invalid thread or lifecycle"); }
    }
    /** @brief Runs a real worker proposal through the prepared source and explicit owner pump before acknowledging success. */
    static void OwnerTransaction(helen::script::PreparedLivePack& session, helen::script::tests::OwnerTransactionFactoryFixture& factory) {
        using namespace helen::script;
        if (factory.Calls != 1 || !factory.Observed || !factory.Requested || !factory.Observed->get().Calls.empty()) {
            throw std::runtime_error("Recipe construction or worker startup executed native phases");
        }
        if (Lifecycle(session,"Helen_ReadOwner")!=10) { throw std::runtime_error("Initial native owner menu read failed"); }
        factory.Observed->get().Native=11;
        if (Lifecycle(session,"Helen_ReadOwner")!=11 || !factory.Observed->get().Calls.empty() || session.TakeCompletion()) {
            throw std::runtime_error("Native owner menu read was cached or submitted a worker event");
        }
        factory.Observed->get().Native=10;
        std::array<std::byte,16> readArgument{};
        std::array<std::byte,16> readResult{};
        const std::uint32_t numericTag=3;
        std::memcpy(readArgument.data(),&numericTag,sizeof(numericTag));
        RejectMenu(session,"Helen_ReadMode",readArgument,1,readResult);
        if (Lifecycle(session,"Helen_CaptureModes")!=4) { throw std::runtime_error("Prepared catalog capture returned wrong count"); }
        double catalogIndex=3;
        std::memcpy(readArgument.data()+8,&catalogIndex,sizeof(catalogIndex));
        if (!session.TryDispatchMenu("Helen_ReadMode",readArgument,1,readResult)) { throw std::runtime_error("Catalog read binding missing"); }
        double catalogValue=0;
        std::memcpy(&catalogValue,readResult.data()+4,sizeof(catalogValue));
        if (catalogValue!=1080) { throw std::runtime_error("Prepared catalog read changed native data"); }
        for (double invalid : {-1.0,0.5,4.0,131072.0,std::numeric_limits<double>::infinity()}) {
            std::memcpy(readArgument.data()+8,&invalid,sizeof(invalid));
            RejectMenu(session,"Helen_ReadMode",readArgument,1,readResult);
        }
        RejectMenu(session,"Helen_ReadMode",{},0,readResult);
        RejectMenu(session,"Helen_CaptureModes",readArgument,1,readResult);
        RejectMenu(session,"Helen_ReadOwner",readArgument,1,readResult);
        std::thread foreignRead([&] {
            RejectMenu(session,"Helen_ReadOwner",{},0,readResult);
            RejectMenu(session,"Helen_CaptureModes",{},0,readResult);
            RejectMenu(session,"Helen_ReadMode",readArgument,1,readResult);
        });
        foreignRead.join();
        std::uint64_t ticket = 0;
        if (session.TrySubmit("owner.apply", std::array<double, 1>{10}, ticket) != NativeSubmitStatus::Accepted ||
            WaitForSingleObject(*factory.Requested, 5000) != WAIT_OBJECT_0 || session.TakeCompletion()) {
            throw std::runtime_error("Owner proposal did not queue or was acknowledged prematurely");
        }
        const ULONGLONG deadline = GetTickCount64()+5000;
        while (factory.Observed->get().Calls.empty()) {
            const ULONGLONG now = GetTickCount64();
            if (now >= deadline || MsgWaitForMultipleObjectsEx(0,nullptr,static_cast<DWORD>(deadline-now),QS_POSTMESSAGE,MWMO_INPUTAVAILABLE)!=WAIT_OBJECT_0) {
                throw std::runtime_error("Prepared owner notification did not reach the native message loop");
            }
            MSG message{};
            if (PeekMessageW(&message,nullptr,0,0,PM_REMOVE)) { DispatchMessageW(&message); }
        }
        Complete(session, ticket, 31);
        if (factory.Observed->get().Native != 20 || factory.Observed->get().Published != 20) {
            throw std::runtime_error("Prepared owner transaction did not publish verified native state");
        }
        if (Lifecycle(session,"Helen_ReadOwner")!=20) { throw std::runtime_error("Owner menu read missed applied native state"); }
        std::cout << "PREPARED_OWNER_MESSAGE_PASS\n";
    }
    /** @brief Reads rejected/locked operation status through actual menu records while keeping unrelated immediate reads and submissions active. */
    static void OwnerMenuFailures(helen::script::PreparedLivePack& session, helen::script::tests::OwnerTransactionFactoryFixture& factory) {
        using namespace helen::script;
        const double scale = ReadMenu(session);
        for (int phase : {1,2,0}) {
            factory.Observed->get().FailurePhase = phase;
            std::array<std::byte,16> argument{};
            std::array<std::byte,16> result{};
            argument[0] = std::byte{3};
            const double baseline = 20;
            std::memcpy(argument.data()+8,&baseline,8);
            if (!session.TryDispatchMenu("Helen_ApplyOwner",argument,1,result)) { throw std::runtime_error("Owner menu binding missing"); }
            double submitted;
            std::memcpy(&submitted,result.data()+4,8);
            if (submitted != 0 || WaitForSingleObject(*factory.Requested,5000) != WAIT_OBJECT_0 || session.PumpOwnerTransactions() != 1) {
                throw std::runtime_error("Owner menu failure was not admitted and pumped");
            }
            if (session.MenuFailure()) { throw std::runtime_error("New menu admission retained a previous failure cause"); }
            const HANDLE signals[]{session.CompletionEvent(),session.StopEvent()};
            if (WaitForMultipleObjects(2,signals,FALSE,5000) != WAIT_OBJECT_0 ||
                Lifecycle(session,"Helen_Status") != (phase == 1 ? 6 : 7) ||
                session.State() != LiveSupervisorState::Ready || ReadMenu(session) != scale || session.TakeCompletion()) {
                throw std::runtime_error("Owner menu failure killed reads, leaked completion or lost rejected/locked status");
            }
            const auto cause = session.MenuFailure();
            if (!cause) { throw std::runtime_error("Menu status lost its native diagnostic cause"); }
            bool preserved = false;
            try { std::rethrow_exception(cause); }
            catch (int failedPhase) { preserved = phase != 0 && failedPhase == phase; }
            catch (const std::logic_error&) { preserved = phase == 0; }
            if (!preserved) { throw std::runtime_error("Menu diagnostic changed the original native exception"); }
            if (phase==1) {
                if (Lifecycle(session,"Helen_ReadOwner")!=20) { throw std::runtime_error("Preflight refusal disabled a valid native read"); }
            } else {
                std::array<std::byte,16> lockedRead{};
                RejectMenu(session,"Helen_ReadOwner",{},0,lockedRead);
            }
        }
        if (factory.Observed->get().Calls.size() != 8 || factory.Observed->get().Published != 20) {
            throw std::runtime_error("Locked owner menu request reentered mutation or published success");
        }
        if (Lifecycle(session,"Helen_Close") != 3 || ReadMenu(session) != scale || session.MenuFailure()) {
            throw std::runtime_error("Failed menu lifetime could not be explicitly closed");
        }
        const HANDLE signals[]{session.CompletionEvent(),session.StopEvent()};
        if (SubmitMenu(session,3) != 0 || WaitForMultipleObjects(2,signals,FALSE,5000) != WAIT_OBJECT_0 ||
            Lifecycle(session,"Helen_Status") != 2 || ReadMenu(session) != 4) {
            throw std::runtime_error("Unrelated subtitle menu stopped working after owner failure");
        }
    }
    /** @brief Calls a zero-argument lifecycle binding using real borrowed primitive storage. */
    static double Lifecycle(helen::script::PreparedLivePack& session, std::string_view name) {
        std::array<std::byte, 16> result{};
        if (!session.TryDispatchMenu(name, {}, 0, result) || result[0] != std::byte{3}) {
            throw std::runtime_error("Approved menu lifetime callback did not return a numeric status");
        }
        double value;
        std::memcpy(&value, result.data() + 4, 8);
        return value;
    }
    /** @brief Submits an ordinary subtitle event through numeric menu records and returns native admission status. */
    static double SubmitMenu(helen::script::PreparedLivePack& session, double state) {
        std::array<std::byte, 16> argument{};
        std::array<std::byte, 16> result{};
        argument[0] = std::byte{3};
        std::memcpy(argument.data() + 8, &state, 8);
        if (!session.TryDispatchMenu("Helen_ChangeFont", argument, 1, result)) {
            throw std::runtime_error("Menu submit lost installed ownership");
        }
        double status;
        std::memcpy(&status, result.data() + 4, 8);
        return status;
    }
    /** @brief Detects completion theft, overlapping menu admission, cancellation replay and lifecycle mutation before record validation. */
    static void MenuLifetime(helen::script::PreparedLivePack& session,bool catalog) {
        using namespace helen::script;
        if (SubmitMenu(session, 3) != 0 || SubmitMenu(session, 2) != 1) {
            throw std::runtime_error("Menu allowed overlapping operations before completion consumption");
        }
        std::uint64_t ticket = 999;
        if (session.TrySubmit("scale.change", std::array<double, 1>{3}, ticket) != NativeSubmitStatus::Busy || ticket != 999) {
            throw std::runtime_error("Native submission overlapped a menu-owned completion");
        }
        const HANDLE signals[]{session.CompletionEvent(), session.StopEvent()};
        if (WaitForMultipleObjects(2, signals, FALSE, 5000) != WAIT_OBJECT_0 || Lifecycle(session, "Helen_Status") != 2 ||
            session.TakeCompletion() || ReadMenu(session) != 4) {
            throw std::runtime_error("Menu status did not consume exactly its verified applied completion");
        }
        if (SubmitMenu(session, 4) != 0 || WaitForMultipleObjects(2, signals, FALSE, 5000) != WAIT_OBJECT_0) {
            throw std::runtime_error("Menu could not start its next operation after status consumption");
        }
        std::array<std::byte, 16> invalid{};
        RejectMenu(session, "Helen_Close", invalid, 1, invalid);
        invalid[0] = std::byte{4};
        RejectMenu(session, "Helen_Close", {}, 0, invalid);
        if (Lifecycle(session, "Helen_Status") != 2) { throw std::runtime_error("Invalid cancellation revoked the completed menu operation"); }
        if (SubmitMenu(session, 5) != 0 || WaitForMultipleObjects(2, signals, FALSE, 5000) != WAIT_OBJECT_0 ||
            Lifecycle(session, "Helen_Close") != 3 || Lifecycle(session, "Helen_Status") != 3 || session.TakeCompletion()) {
            throw std::runtime_error("Cancelled menu context replayed a stale completion");
        }
        if (ReadMenu(session) != 8) { throw std::runtime_error("Cancellation incorrectly rolled back an already applied mutation"); }
        if (catalog) {
            std::array<std::byte,16> argument{};
            std::array<std::byte,16> result{};
            const std::uint32_t tag=3;
            std::memcpy(argument.data(),&tag,sizeof(tag));
            RejectMenu(session,"Helen_ReadMode",argument,1,result);
            if (Lifecycle(session,"Helen_CaptureModes")!=4 || !session.TryDispatchMenu("Helen_ReadMode",argument,1,result)) {
                throw std::runtime_error("New menu context could not capture fresh modes");
            }
            double value=0;
            std::memcpy(&value,result.data()+4,sizeof(value));
            if (value!=1280) { throw std::runtime_error("New catalog generation returned wrong native value"); }
        }
        if (session.TrySubmit("scale.change", std::array<double, 1>{3}, ticket) != NativeSubmitStatus::Accepted) {
            throw std::runtime_error("Cancellation left completed native capacity occupied");
        }
        if (WaitForMultipleObjects(2, signals, FALSE, 5000) != WAIT_OBJECT_0 || Lifecycle(session, "Helen_Status") != 3) {
            throw std::runtime_error("Menu status claimed a new ordinary native completion");
        }
        const auto completion = session.TakeCompletion();
        if (!completion || completion->Ticket != ticket || completion->Generation != 2 || completion->EventId != 9) {
            throw std::runtime_error("Status stole native completion or cancellation lost context generation");
        }
    }
    /** @brief Reads an approved scalar from actual primitive result storage without sending an event or waiting for a worker. */
    static double ReadMenu(helen::script::PreparedLivePack& session) {
        std::array<std::byte, 16> result;
        result.fill(std::byte{0x5A});
        result[0] = std::byte{0};
        if (!session.TryDispatchMenu("Helen_ReadScale", {}, 0, result) || result[0] != std::byte{3}) {
            throw std::runtime_error("Prepared menu did not dispatch its approved immediate read");
        }
        double value;
        std::memcpy(&value, result.data() + 4, 8);
        for (unsigned index : {1U, 2U, 3U, 12U, 13U, 14U, 15U}) {
            if (result[index] != std::byte{0x5A}) { throw std::runtime_error("Menu result overwrote opaque engine bytes"); }
        }
        return value;
    }
    /** @brief Requires an owned invalid record call to fail before any output mutation; later ticket checks detect accidental enqueue. */
    static void RejectMenu(helen::script::PreparedLivePack& session, std::string_view name,
        std::span<const std::byte> arguments, unsigned count, std::span<std::byte> result) {
        std::array<std::byte, 16> before{};
        if (result.size() > before.size()) { throw std::logic_error("Invalid test result bound"); }
        std::copy(result.begin(), result.end(), before.begin());
        bool rejected = false;
        try { (void)session.TryDispatchMenu(name, arguments, count, result); }
        catch (const std::logic_error&) { rejected = true; }
        if (!rejected || !std::equal(result.begin(), result.end(), before.begin())) {
            throw std::runtime_error("Invalid menu call was accepted or mutated result storage");
        }
    }
    /** @brief Exercises record, authority and thread failures against the actual initialized restricted-worker session. */
    static void MenuFailures(helen::script::PreparedLivePack& session) {
        std::array<std::byte, 16> argument{};
        std::array<std::byte, 16> result{};
        if (session.TryDispatchMenu("stock.unowned", argument, std::numeric_limits<unsigned>::max(), result)) {
            throw std::runtime_error("Generic menu bridge claimed an unapproved stock callback");
        }
        if (result != std::array<std::byte, 16>{}) { throw std::runtime_error("Unowned callback changed result bytes"); }
        RejectMenu(session, "Helen_ReadScale", argument, 1, result);
        RejectMenu(session, "Helen_Status", argument, 1, result);
        RejectMenu(session, "Helen_ChangeFont", argument, 65, result);
        RejectMenu(session, "Helen_ChangeFont", std::span<const std::byte>(argument).first(15), 1, result);
        RejectMenu(session, "Helen_ChangeFont", argument, 1, result);
        argument[0] = std::byte{3};
        result[0] = std::byte{4};
        RejectMenu(session, "Helen_ChangeFont", argument, 1, result);
        result[0] = std::byte{0};
        RejectMenu(session, "Helen_ChangeFont", argument, 1, std::span<std::byte>(result).first(15));
        const double nonfinite = std::numeric_limits<double>::quiet_NaN();
        std::memcpy(argument.data() + 8, &nonfinite, 8);
        RejectMenu(session, "Helen_ChangeFont", argument, 1, result);
        std::exception_ptr threadFailure;
        std::thread foreign([&session, &result, &threadFailure] {
            try {
                RejectMenu(session, "Helen_ReadScale", {}, 0, result);
                RejectMenu(session, "Helen_Status", {}, 0, result);
                RejectMenu(session, "Helen_Close", {}, 0, result);
                RejectPump(session);
                bool diagnosticRejected = false;
                try { (void)session.MenuFailure(); } catch (const std::logic_error&) { diagnosticRejected = true; }
                if (!diagnosticRejected) { throw std::runtime_error("Foreign thread accessed menu failure state"); }
            }
            catch (...) { threadFailure = std::current_exception(); }
        });
        foreign.join();
        if (threadFailure) { std::rethrow_exception(threadFailure); }
        if (!session.TryDispatchMenu("Helen_ChangeFont", {}, 0, result) || result[0] != std::byte{3}) {
            throw std::runtime_error("Wrong-arity submission lost its explicit native rejection status");
        }
        double status;
        std::memcpy(&status, result.data() + 4, 8);
        if (status != 4 || ReadMenu(session) != 2) { throw std::runtime_error("Invalid menu submission changed committed native state"); }
    }
    /** @brief Waits only in the test harness, then verifies native completion correlation after target publication. */
    static void Complete(helen::script::PreparedLivePack& session, std::uint64_t ticket, std::uint32_t event) {
        const HANDLE signals[]{session.CompletionEvent(), session.StopEvent()};
        if (WaitForMultipleObjects(2, signals, FALSE, 5000) != WAIT_OBJECT_0) {
            throw std::runtime_error("Prepared completion failed: " + std::string(session.FailureMessage()));
        }
        const auto completion = session.TakeCompletion();
        if (!completion || completion->Ticket != ticket || completion->EventId != event) {
            throw std::runtime_error("Prepared completion identity mismatch: expected event=" + std::to_string(event) +
                " ticket=" + std::to_string(ticket) + (completion ? " actual event=" + std::to_string(completion->EventId) +
                " ticket=" + std::to_string(completion->Ticket) : " actual=absent"));
        }
    }
    /** @brief Requires all six policy states to persist and publish through the installed approval before acknowledging completion. */
    static void Persistent(helen::script::PreparedLivePack& session, helen::RuntimeValueStore& values,
        const std::filesystem::path& gameRoot, std::uint64_t nextTicket) {
        const std::array<double, 6> scales{1, 1.5, 2, 4, 6, 8};
        const std::array<std::string, 6> files{"[HUD]\r\nFont=5", "[HUD]\r\nFont=6", "[HUD]\r\nFont=7",
            "[HUD]\r\nFont=8", "[HUD]\r\nFont=9", "[HUD]\r\nFont=10"};
        for (std::size_t state = 0; state < scales.size(); ++state) {
            std::uint64_t ticket = 0;
            std::array<std::byte, 16> argument{};
            std::array<std::byte, 16> result{};
            argument[0] = std::byte{3};
            const double input = static_cast<double>(state);
            std::memcpy(argument.data() + 8, &input, 8);
            if (!session.TryDispatchMenu("Helen_ChangeFont", argument, 1, result) || result[0] != std::byte{3}) {
                throw std::runtime_error("Prepared menu did not dispatch its approved persistent event");
            }
            double status;
            std::memcpy(&status, result.data() + 4, 8);
            if (status != 0) { throw std::runtime_error("Prepared menu submission was not accepted"); }
            ticket = nextTicket + state;
            Complete(session, ticket, 23);
            if (Lifecycle(session, "Helen_Status") != 2 || Lifecycle(session, "Helen_Status") != 2) {
                throw std::runtime_error("Native consumption did not retain menu application status");
            }
            if (values.TryGetDouble("hud.scale") != scales[state] || ReadMenu(session) != scales[state] ||
                helen::SessionIniOverlay::ReadBytes(gameRoot / "font.ini") != files[state] ||
                std::filesystem::exists(gameRoot / "font.ini.helenhook-recovery.json")) {
                throw std::runtime_error("Prepared persistent completion preceded verified file/scalar publication or cleanup");
            }
        }
    }
    /** @brief Loads actual pack/profile/image/SID authority; owner cases additionally supply a native-only fixture recipe factory. */
    static void Run(const std::filesystem::path& root, const std::wstring& mode) {
        using namespace helen::script;
        helen::RuntimeLayout layout;
        layout.GameRoot = root / "game";
        layout.HelenRoot = layout.GameRoot / "helengamehook";
        layout.PacksDirectory = layout.HelenRoot / "packs";
        layout.ConfigDirectory = layout.HelenRoot / "config";
        const auto loaded = helen::PackRepository().LoadPackSetForExecutable(layout.PacksDirectory, "fixture.exe", 123, std::string(64, 'a'), {"neutral-live"});
        helen::ActivePackSet packs;
        std::string failure;
        if (!loaded || !helen::ActivePackSetBuilder().TryBuild(*loaded, packs, failure) || packs.LoadedPacks.size() != 1) {
            throw std::runtime_error("Neutral split-pack fixture failed to load: " + failure);
        }
        helen::RuntimeValueStore values;
        for (const auto& slot : packs.RuntimeSlots) {
            if (!values.RegisterSlot(slot)) { throw std::runtime_error("Neutral slot registration failed"); }
        }
        const helen::FileWriteRouteResolver resolver(layout.GameRoot, layout.GameRoot / "documents");
        std::vector<helen::FileWriteRoute> routes;
        if (!resolver.TryResolve(packs.FileWriteRoutes, routes, failure)) { throw std::runtime_error("Neutral route resolution failed: " + failure); }
        helen::FileWriteRoutingService routing(root / "cache", layout.GameRoot);
        DWORD error = 0;
        if (!routing.Initialize(routes, error)) { throw std::runtime_error("Neutral routing initialization failed"); }
        std::unique_ptr<PreparedLivePack> session;
        helen::script::tests::OwnerTransactionFactoryFixture ownerFactory;
        ownerFactory.ForeignSource = mode == L"OwnerForeignSource";
        ownerFactory.MessageDispatch = mode == L"OwnerTransaction";
        const bool useOwnerFactory = mode == L"OwnerTransaction" || mode == L"OwnerForeignPack" || mode == L"OwnerForeignSource";
        bool rejected = false;
        try { session = PreparedLivePack::Create(layout, packs.LoadedPacks[0], values, resolver, &routing, useOwnerFactory ? &ownerFactory : nullptr); }
        catch (const std::exception& error) {
            const std::string message = error.what();
            if ((mode == L"WrongHash" && message.find("approved SHA-256") != std::string::npos) ||
                ((mode == L"ForeignPack" || mode == L"OwnerForeignPack") && message.find("requesting pack/build/lifecycle") != std::string::npos) ||
                (mode == L"OwnerMissingFactory" && message.find("native recipe factory") != std::string::npos) ||
                (mode == L"OwnerForeignSource" && message.find("own source mailbox") != std::string::npos) ||
                (mode == L"PendingRecovery" && message.find("unresolved recovery evidence") != std::string::npos)) { rejected = true; }
            else { throw; }
        }
        if (mode == L"WrongHash" || mode == L"ForeignPack" || mode == L"PendingRecovery" || mode == L"OwnerForeignPack" || mode == L"OwnerMissingFactory" || mode == L"OwnerForeignSource") {
            if (!rejected || values.TryGetDouble("hud.scale") != 1) { throw std::runtime_error("Expected prepared admission refusal missing"); }
            if (ownerFactory.Calls != (mode == L"OwnerForeignSource" ? 1U : 0U)) { throw std::runtime_error("Native recipe factory ran at the wrong admission boundary"); }
            return;
        }
        if (!session) { throw std::runtime_error("Prepared session was not created"); }
        RejectPump(*session);
        std::array<std::byte, 16> inactiveResult{};
        RejectMenu(*session, "Helen_ReadScale", {}, 0, inactiveResult);
        if (Lifecycle(*session, "Helen_Status") != 4) { throw std::runtime_error("Inactive menu status did not report unavailable"); }
        std::uint64_t ticket = 999;
        if (session->TrySubmit("scale.change", std::array<double, 1>{3}, ticket) != NativeSubmitStatus::Closed || ticket != 999) {
            throw std::runtime_error("Prepared session accepted an event before activation");
        }
        try { session->Start(); }
        catch (const std::exception& error) {
            if (mode == L"BadSource" && std::string(error.what()).find("prepared source failure") != std::string::npos) {
                if (values.TryGetDouble("hud.scale") != 1 || session->State() != LiveSupervisorState::Failed) { throw std::runtime_error("Startup failure changed native authority"); }
                if (Lifecycle(*session, "Helen_Status") != 5) { throw std::runtime_error("Terminal failure was not observable through menu status"); }
                return;
            }
            throw;
        }
        if (mode != L"Valid" && mode != L"OwnerTransaction") { throw std::runtime_error("Expected source rejection was not observed"); }
        if (mode == L"OwnerTransaction") { OwnerTransaction(*session, ownerFactory); }
        if (ReadMenu(*session) != 2) { throw std::runtime_error("Menu read did not expose saved initialization immediately"); }
        if (Lifecycle(*session, "Helen_Status") != 0) { throw std::runtime_error("New menu context was not idle"); }
        MenuFailures(*session);
        if (values.TryGetDouble("hud.scale") != 2 ||
            helen::SessionIniOverlay::ReadBytes(layout.GameRoot / "font.ini") != "[HUD]\r\nFont=7\r\n") {
            throw std::runtime_error("Prepared startup did not initialize saved scalar without rewriting the original");
        }
        if (session->TrySubmit("font.initialize", std::array<double, 2>{1, 10}, ticket) != NativeSubmitStatus::Invalid || ticket != 999) {
            throw std::runtime_error("Initialization-only event became a callable live operation");
        }
        if (session->TrySubmit("unknown", {}, ticket) != NativeSubmitStatus::Invalid || ticket != 999 ||
            session->TrySubmit("scale.change", std::array<double, 1>{6}, ticket) != NativeSubmitStatus::Invalid || ticket != 999) {
            throw std::runtime_error("Prepared callback admission widened approved event authority");
        }
        if (session->TrySubmit("scale.change", std::array<double, 1>{3}, ticket) != NativeSubmitStatus::Accepted) { throw std::runtime_error("Prepared scalar event rejected"); }
        if (Lifecycle(*session, "Helen_Status") != 0) { throw std::runtime_error("Menu status claimed an ordinary native operation"); }
        if (SubmitMenu(*session, 3) != 1) { throw std::runtime_error("Menu submission admitted alongside outstanding native work"); }
        Complete(*session, ticket, 9);
        if (values.TryGetDouble("hud.scale") != 4) { throw std::runtime_error("Compiled neutral handler did not update native slot"); }
        if (session->TrySubmit("visual.change", std::array<double, 2>{1, 1}, ticket) != NativeSubmitStatus::Accepted) { throw std::runtime_error("Prepared INI event rejected"); }
        Complete(*session, ticket, 17);
        const auto diagnostics = routing.GetRouteDiagnostics();
        if (helen::SessionIniOverlay::ReadBytes(diagnostics[0].OriginalPath) != "[Visual]\r\nEnabled=False\r\n" ||
            helen::SessionIniOverlay::ReadBytes(diagnostics[0].OverlayPath) != "[Visual]\r\nEnabled=True\r\n") {
            throw std::runtime_error("Prepared INI event changed the wrong file");
        }
        Persistent(*session, values, layout.GameRoot, ticket + 1);
        MenuLifetime(*session,mode==L"OwnerTransaction");
        if (mode == L"OwnerTransaction") {
            OwnerMenuFailures(*session,ownerFactory);
            if (session->TrySubmit("owner.apply", std::array<double, 1>{20}, ticket) != NativeSubmitStatus::Accepted ||
                WaitForSingleObject(*ownerFactory.Requested, 5000) != WAIT_OBJECT_0) {
                throw std::runtime_error("Shutdown fixture did not reach pending owner execution");
            }
        }
        session->Stop();
        RejectPump(*session);
        if (mode == L"OwnerTransaction" && (ownerFactory.Observed->get().Calls.size() != 8 || ownerFactory.Observed->get().Published != 20)) {
            throw std::runtime_error("Shutdown executed an unpumped owner transaction");
        }
        if (Lifecycle(*session, "Helen_Status") != 4) { throw std::runtime_error("Stopped menu status did not report unavailable"); }
        RejectMenu(*session, "Helen_ReadScale", {}, 0, inactiveResult);
        if (session->TrySubmit("scale.change", std::array<double, 1>{0}, ticket) != NativeSubmitStatus::Closed) {
            throw std::runtime_error("Stopped prepared session retained callback authority");
        }
    }
};
}
/** @brief Uses only explicit pre-staged fixture roots; profile/permission installation belongs to the external checked runner. */
int wmain(int argc, wchar_t** argv) {
    SetErrorMode(0x8003);
    try {
        if (argc != 3) { throw std::invalid_argument("Require staged fixture root and case"); }
        PreparedLivePackTests::Run(std::filesystem::path(argv[1]), argv[2]);
        std::cout << "PREPARED_LIVE_PACK_PASS\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
    catch (int phase) { std::cerr << "Native phase exception escaped menu status: " << phase << '\n'; return 1; }
}
