#include "ApprovedOwnerTransaction.h"
#include "BoundLivePack.h"
#include "OwnerTransactionFixture.h"
#include "CatalogTransactionFixture.h"
#include <HelenHook/FileWriteRouteResolver.h>
#include <HelenHook/RuntimeValueStore.h>
#include <HelenHook/JsonParser.h>
#include <array>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <semaphore>
#include <thread>

namespace {
/** @brief Reports contract failures in Release fixtures. */
void Require(bool condition, const char* message) {
    if (!condition) { throw std::runtime_error(message); }
}
/** @brief Supplies an actual strict profile without addresses, paths or script-selected native code. */
std::string ProfileText(std::string_view target = R"({"kind":"owner-transaction","recipe":"settings.apply"})") {
    return std::string(R"({"schemaVersion":1,"id":"fixture.live","packId":"fixture","buildId":"retail","source":"handler.js","worker":"worker.exe","workerSha256":"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA","containerName":"HelenHook.Script.aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa","events":[{"id":31,"name":"settings.apply","inputs":[{"minimum":0,"maximum":100,"integerOnly":true}],"outputs":[{"minimum":0,"maximum":100,"integerOnly":true}],"target":)") + std::string(target) + "}]}";
}
/** @brief Constructs a native registration with an owned transaction and an explicit source lifetime. */
std::unique_ptr<helen::script::ApprovedOwnerTransaction> Registration(helen::script::NativeEventMailbox& mailbox,
    std::string pack = "fixture", std::string build = "retail", std::string recipe = "settings.apply") {
    return std::make_unique<helen::script::ApprovedOwnerTransaction>(std::move(pack), std::move(build), std::move(recipe),
        mailbox, std::make_unique<helen::script::tests::OwnerTransactionFixture>());
}
/** @brief Builds only enough own-pack declarations to admit the parsed live profile. */
helen::LoadedBuildPack Pack() {
    helen::LoadedBuildPack pack;
    pack.Pack.Id = "fixture";
    pack.Build.Id = "retail";
    pack.Build.LiveScriptIds = {"fixture.live"};
    return pack;
}
/** @brief Requires malformed or unowned native registrations to fail before any operation can execute. */
void RejectAdmission() {
    using namespace helen::script;
    const LiveScriptProfile profile = LiveScriptProfile::Parse(ProfileText());
    helen::RuntimeValueStore values;
    const helen::FileWriteRouteResolver resolver(std::filesystem::current_path(), std::filesystem::current_path());
    for (unsigned mode = 0; mode < 7; ++mode) {
        NativeEventMailbox mailbox;
        std::vector<std::unique_ptr<ApprovedOwnerTransaction>> registrations;
        if (mode == 1) { registrations.push_back(Registration(mailbox, "other")); }
        if (mode == 2) { registrations.push_back(Registration(mailbox, "fixture", "other")); }
        if (mode == 3) { registrations.push_back(Registration(mailbox)); registrations.push_back(Registration(mailbox)); }
        if (mode == 4) { registrations.push_back(Registration(mailbox)); registrations.push_back(Registration(mailbox, "fixture", "retail", "unused")); }
        if (mode == 5) { registrations.push_back(nullptr); }
        if (mode == 6) { registrations.push_back(Registration(mailbox, "fixture", "retail", "unknown")); }
        bool rejected = false;
        try { (void)BoundLivePack::Create(profile, Pack(), values, resolver, nullptr, std::move(registrations)); }
        catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected, "Unowned, absent, duplicate or unused native registration admitted");
    }
    for (std::string_view target : {R"({"kind":"owner-transaction"})", R"({"kind":"owner-transaction","recipe":"../code"})",
        R"({"kind":"owner-transaction","recipe":"settings.apply","address":123})"}) {
        bool rejected = false;
        try { (void)LiveScriptProfile::Parse(ProfileText(target)); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected, "Malformed native recipe approval accepted");
    }
    std::string reused = ProfileText();
    const std::size_t eventStart = reused.find("\"events\":[") + 10;
    std::string secondEvent = reused.substr(eventStart, reused.size() - eventStart - 2);
    secondEvent.replace(secondEvent.find("\"id\":31"), 7, "\"id\":32");
    secondEvent.replace(secondEvent.find("\"name\":\"settings.apply\""), 23, "\"name\":\"settings.other\"");
    reused.insert(reused.size() - 2, "," + secondEvent);
    const LiveScriptProfile reusedProfile = LiveScriptProfile::Parse(reused);
    NativeEventMailbox reusedSource;
    std::vector<std::unique_ptr<ApprovedOwnerTransaction>> reusedRegistrations;
    reusedRegistrations.push_back(Registration(reusedSource));
    bool reusedRejected = false;
    try { (void)BoundLivePack::Create(reusedProfile, Pack(), values, resolver, nullptr, std::move(reusedRegistrations)); }
    catch (const std::invalid_argument&) { reusedRejected = true; }
    Require(reusedRejected, "Two events acquired the same native transaction lifetime");
    for (const std::string member : {"inputs", "outputs"}) {
        std::string empty = ProfileText();
        const std::size_t begin = empty.find("\"" + member + "\":[") + member.size() + 4;
        empty.erase(begin, empty.find(']', begin) - begin);
        bool rejected = false;
        try { (void)LiveScriptProfile::Parse(empty); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected, "Owner transaction admitted an empty numeric contract");
    }
    std::string initialization = ProfileText();
    initialization.insert(initialization.size() - 3, R"(,"initialize":{"kind":"persistent-ini","setting":"font"})");
    bool initializationRejected = false;
    try { (void)LiveScriptProfile::Parse(initialization); } catch (const std::invalid_argument&) { initializationRejected = true; }
    Require(initializationRejected, "Owner transaction acquired startup-only scalar initialization authority");
    bool missingImplementation = false;
    try { ApprovedOwnerTransaction absent("fixture", "retail", "settings.apply", reusedSource, nullptr); }
    catch (const std::invalid_argument&) { missingImplementation = true; }
    Require(missingImplementation, "Native recipe admitted absent required ownership");
}
/** @brief Requires explicit readable ownership and fixed field bounds before admitting a native menu callback. */
void ReadAdmission() {
    using namespace helen::script;
    const auto layout=helen::JsonParser::Parse(R"({"id":"menu.numeric","kind":"x86-vtable","arguments":{"recordSize":16,"tagOffset":0,"tagWidth":4,"numberOffset":8,"numberTag":3,"undefinedTag":0},"result":{"recordSize":16,"tagOffset":0,"tagWidth":1,"numberOffset":4,"numberTag":3,"undefinedTag":0},"resultOffset":32,"originalMethodIndex":1})");
    for (const std::string kind : {"read-owner-state","capture-owner-catalog","read-owner-catalog"}) {
    for (unsigned mode=0; mode<3; ++mode) {
        auto pack=Pack();
        pack.Build.ExternalInterface=helen::X86ExternalInterfaceDefinition::Parse(*layout);
        std::string document=ProfileText();
        document.pop_back();
        document+=R"(,"menu":{"interface":"menu.numeric","bindings":[{"name":"Helen_Read","kind":")"+kind+R"(","target":"settings.apply","field":)";
        document+=(mode==1 ? "1" : "0");
        document+="}]}}";
        const auto profile=LiveScriptProfile::Parse(document);
        NativeEventMailbox mailbox;
        helen::RuntimeValueStore values;
        const helen::FileWriteRouteResolver resolver(std::filesystem::current_path(),std::filesystem::current_path());
        std::vector<std::unique_ptr<ApprovedOwnerTransaction>> registrations;
        if (mode==0) { registrations.push_back(Registration(mailbox)); }
        else if (kind=="read-owner-state") { registrations.push_back(ApprovedOwnerTransaction::CreateReadable("fixture","retail","settings.apply",mailbox,std::make_unique<tests::OwnerTransactionFixture>())); }
        else { registrations.push_back(ApprovedOwnerTransaction::CreateCatalogReadable("fixture","retail","settings.apply",mailbox,std::make_unique<tests::CatalogTransactionFixture>())); }
        bool rejected=false;
        try {
            auto bound=BoundLivePack::Create(profile,pack,values,resolver,nullptr,std::move(registrations));
            Require(mode==2 && bound->ReadOwnerField("settings.apply",0)==10,"Native menu admission lost exact readable ownership");
            if (kind!="read-owner-state") {
                Require(bound->CaptureOwnerCatalog("settings.apply",0)==4,"Catalog capture lost native ownership");
                Require(bound->ReadOwnerCatalogValue("settings.apply",0,3)==1080,"Catalog read did not use the owned snapshot");
            }
        } catch (const std::invalid_argument&) { rejected=true; }
        Require(rejected==(mode!=2),"Native read admitted a mutation-only recipe or an out-of-range field");
    }
    }
}
/** @brief Drives a parsed, admitted owner event through the actual router and two-thread adapter. */
void Execute(unsigned mode) {
    using namespace helen::script;
    NativeEventMailbox mailbox;
    auto transaction = std::make_unique<tests::OwnerTransactionFixture>();
    transaction->CorruptApplied = mode == 1;
    tests::OwnerTransactionFixture& observed = *transaction;
    std::vector<std::unique_ptr<ApprovedOwnerTransaction>> registrations;
    registrations.push_back(std::make_unique<ApprovedOwnerTransaction>("fixture", "retail", "settings.apply", mailbox, std::move(transaction)));
    const HANDLE requested = registrations.back()->RequestEvent();
    helen::RuntimeValueStore values;
    const helen::FileWriteRouteResolver resolver(std::filesystem::current_path(), std::filesystem::current_path());
    const LiveScriptProfile profile = LiveScriptProfile::Parse(ProfileText());
    auto bound = BoundLivePack::Create(profile, Pack(), values, resolver, nullptr, std::move(registrations));
    const LiveEventProfile* event = bound->FindEvent("settings.apply");
    Require(event != nullptr, "Approved owner event disappeared");
    std::uint64_t ticket = 0;
    Require(mailbox.TrySubmit(event->Contract.Id(), std::array<double, 1>{10}, ticket) == NativeSubmitStatus::Accepted, "Source rejected request");
    helen::sandbox::NativeHandle alive(CreateEventW(nullptr, TRUE, FALSE, nullptr));
    Require(alive.Get() != nullptr, "Worker fixture signal failed");
    std::binary_semaphore finished{0};
    std::exception_ptr failure;
    bool readbackFailed = false;
    std::jthread supervisor([&] {
        try {
            mailbox.BindSupervisor();
            bound->Target().BindWorkerLifetime(alive.Get());
            const auto request = mailbox.TakeRequest();
            Require(request.has_value(), "Native request lost");
            bound->Target().Begin(*request);
            try {
                bound->Target().Apply(*request, std::array<double, 1>{20});
                Require(mailbox.Publish(std::array<double, 1>{20}) == (mode == 0), "Revoked or failed operation was published");
            } catch (const std::runtime_error& error) {
                if (mode != 1 || std::string(error.what()) != "fixture readback mismatch") { throw; }
                readbackFailed = true;
            }
        } catch (...) { failure = std::current_exception(); }
        finished.release();
    });
    // Only the fixture waits; a runtime owner calls Pump from its declared native boundary.
    const bool queued = WaitForSingleObject(requested, 5000) == WAIT_OBJECT_0;
    if (queued) {
        Require(!mailbox.TakeCompletion(), "Owner proposal acknowledged before execution");
        if (mode == 2) { mailbox.AdvanceGeneration(); }
        else if (mode == 3) { mailbox.Close(); }
        if (mode < 2) { Require(bound->PumpOwnerTransactions() == 1, "Approved owner transaction was not pumped"); }
    }
    else { mailbox.Close(); }
    const bool ended = finished.try_acquire_for(std::chrono::seconds(5));
    if (!ended) { mailbox.Close(); }
    supervisor.join();
    if (failure) { std::rethrow_exception(failure); }
    Require(queued && ended, "Bound transaction did not finish");
    const auto completed = mailbox.TakeCompletion();
    if (mode == 0) {
        Require(completed && completed->Ticket == ticket && observed.Published == 20 && observed.Native == 20,
            "Bound transaction failed to publish verified state or lost identity");
    } else if (mode == 1) {
        Require(!completed && readbackFailed && observed.Published == 10 && observed.Native == 21,
            "Failed readback was hidden or published as success");
    } else {
        Require(!completed && observed.Calls.empty() && observed.Published == 10 && observed.Native == 10,
            "Revoked owner transaction ran or published state");
    }
    Require(bound->PumpOwnerTransactions() == 0, "Completed bound transaction executed twice");
}
}
/** @brief Runs owned-memory admission and execution fixtures without launching a game or worker. */
int main() {
    SetErrorMode(0x8003);
    try {
        RejectAdmission();
        ReadAdmission();
        for (unsigned mode = 0; mode < 4; ++mode) { Execute(mode); }
        std::cout << "OWNER_TRANSACTION_ADMISSION_PASS\n"; return 0;
    }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
