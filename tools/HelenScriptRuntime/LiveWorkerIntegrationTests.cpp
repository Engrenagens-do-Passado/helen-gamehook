#include "PreparedLiveHost.h"
#include "PinnedWorkerImage.h"
#include "AppContainerProfile.h"
#include "ScopedFileGrant.h"
#include "LiveWorkerSupervisor.h"
#include "LiveScalarTarget.h"
#include "live-tests/GatedProposalTarget.h"
#include "live-tests/IniWorkerFixture.h"
#include "live-tests/PersistentWorkerFixture.h"
#include "live-tests/GraphicsWorkerFixture.h"
#include "live-tests/OwnerFailureWorkerFixture.h"
#include <HelenHook/RuntimeValueStore.h>
#include <windows.h>
#include <array>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <thread>

namespace {
/** @brief Tests the real prepared LPAC process and retained interpreter, with temporary ACL/profile ownership only in this fixture. */
class LiveWorkerIntegrationTests final {
public:
    /** @brief Exercises cancellation and changed native baselines while the actual supervisor holds a captured operation. */
    static void SlotRevoke(const helen::script::PinnedWorkerImage& image, PSID sid, const std::string& policy, const std::wstring& mode) {
        helen::RuntimeValueStore store;
        if (!store.RegisterSlot({"hud.scale", "float32", 1})) { throw std::runtime_error("Revocation slot setup failed"); }
        helen::script::NativeEventMailbox mailbox;
        std::vector<helen::script::LiveEventContract> contracts;
        contracts.emplace_back(9, std::vector<helen::script::LiveNumberConstraint>{helen::script::LiveNumberConstraint(0, 5, true)},
            std::vector<helen::script::LiveNumberConstraint>{helen::script::LiveNumberConstraint(1, 8, false)});
        helen::script::LiveScalarTarget target(store, "hud.scale", 1, 8);
        helen::script::tests::GatedProposalTarget gated(target);
        helen::script::LiveWorkerSupervisor supervisor(mailbox, image, sid, contracts, &gated);
        supervisor.Start(policy + "\nhelen.onEvent((id,v)=>[BatmanPolicy.SubtitlePolicy.Scale(v[0])]);");
        std::uint64_t ticket = 0;
        if (mailbox.TrySubmit(9, std::array<double, 1>{5}, ticket) != helen::script::NativeSubmitStatus::Accepted) {
            throw std::runtime_error("Revocation request submission failed");
        }
        gated.WaitCaptured();
        if (mode == L"SlotCancel") { (void)mailbox.AdvanceGeneration(); }
        else if (mode == L"SlotClose") { mailbox.Close(); }
        else if (mode == L"SlotStale") {
            if (!store.SetDouble("hud.scale", 2)) { throw std::runtime_error("Native baseline replacement failed"); }
        } else { throw std::invalid_argument("Unknown slot revocation fixture"); }
        gated.Release();
        gated.WaitFinished();
        const double expected = mode == L"SlotStale" ? 2 : 1;
        if (store.TryGetDouble("hud.scale") != expected || gated.Applications() != 0 || gated.Cancellations() != 1) {
            throw std::runtime_error("Revoked or stale proposal was applied to native storage");
        }
        if (mode == L"SlotCancel") {
            if (mailbox.TrySubmit(9, std::array<double, 1>{4}, ticket) != helen::script::NativeSubmitStatus::Accepted) {
                throw std::runtime_error("New generation submission failed");
            }
            const HANDLE signals[]{mailbox.CompletionEvent(), mailbox.StopEvent()};
            if (WaitForMultipleObjects(2, signals, FALSE, 5000) != WAIT_OBJECT_0) {
                throw std::runtime_error("New generation completion missing");
            }
            const auto result = mailbox.TakeCompletion();
            if (!result.has_value() || result->Ticket != ticket || result->Generation != 2 ||
                store.TryGetDouble("hud.scale") != 6 || gated.Applications() != 1) {
                throw std::runtime_error("New generation did not publish independently of canceled work");
            }
        }
        if (mode == L"SlotStale") {
            if (WaitForSingleObject(mailbox.StopEvent(), 5000) != WAIT_OBJECT_0) { throw std::runtime_error("Stale target did not stop worker authority"); }
            bool rejected = false;
            try { supervisor.Stop(); }
            catch (const std::exception& error) {
                if (std::string(error.what()).find("native baseline changed") == std::string::npos) { throw; }
                rejected = true;
            }
            if (!rejected || supervisor.State() != helen::script::LiveSupervisorState::Failed ||
                mailbox.TakeCompletion().has_value()) { throw std::runtime_error("Stale target failure was hidden or published"); }
        } else { supervisor.Stop(); }
    }
    /** @brief Connects all six compiled subtitle states to the same stable float32 storage native hook blobs consume. */
    static void Slot(const helen::script::PinnedWorkerImage& image, PSID sid, const std::string& policy, bool verifyRounding) {
        helen::RuntimeValueStore store;
        if (!store.RegisterSlot({"hud.scale", "float32", 1}) || !store.RegisterSlot({"audio.gain", "float32", 0.75})) {
            throw std::runtime_error("Native slot fixture initialization failed");
        }
        const auto nativeAddress = store.TryGetAddress("hud.scale");
        helen::script::NativeEventMailbox mailbox;
        std::vector<helen::script::LiveEventContract> contracts;
        contracts.emplace_back(9, std::vector<helen::script::LiveNumberConstraint>{helen::script::LiveNumberConstraint(0, 5, true)},
            std::vector<helen::script::LiveNumberConstraint>{helen::script::LiveNumberConstraint(1, 8, false)});
        helen::script::LiveScalarTarget target(store, "hud.scale", 1, 8);
        helen::script::LiveWorkerSupervisor supervisor(mailbox, image, sid, contracts, &target);
        supervisor.Start(verifyRounding ? "helen.onEvent(()=>[1.1]);" :
            policy + "\nhelen.onEvent((id,v)=>[BatmanPolicy.SubtitlePolicy.Scale(v[0])]);");
        const std::vector<double> expectedScales = verifyRounding ? std::vector<double>{1.10000002384185791015625} :
            std::vector<double>{1, 1.5, 2, 4, 6, 8};
        for (std::size_t state = 0; state < expectedScales.size(); ++state) {
            const std::uint64_t generation = mailbox.Generation();
            const std::array<double, 1> input{static_cast<double>(state)};
            std::uint64_t ticket = 0;
            if (mailbox.TrySubmit(9, input, ticket) != helen::script::NativeSubmitStatus::Accepted) {
                throw std::runtime_error("Slot event submission failed");
            }
            // Only the fixture harness waits; the producer and native publication APIs do not wait.
            const HANDLE signals[]{mailbox.CompletionEvent(), mailbox.StopEvent()};
            if (WaitForMultipleObjects(2, signals, FALSE, 5000) != WAIT_OBJECT_0) {
                throw std::runtime_error("Slot fixture failed: " + std::string(supervisor.FailureMessage()));
            }
            const auto proposal = mailbox.TakeCompletion();
            if (!proposal.has_value() || proposal->EventId != 9 || proposal->Ticket != ticket ||
                proposal->Generation != generation || proposal->Values().size() != 1 ||
                proposal->Values()[0] != expectedScales[state]) {
                throw std::runtime_error("Slot proposal identity or Batman policy value mismatch");
            }
            if (store.TryGetDouble("hud.scale") != expectedScales[state] || store.TryGetDouble("audio.gain") != 0.75 ||
                store.TryGetAddress("hud.scale") != nativeAddress) {
                throw std::runtime_error("Restricted worker proposal did not publish to the sole native target");
            }
        }
        supervisor.Stop();
    }
    /** @brief Exercises the production supervisor on its own thread, with the producer submitting through the native mailbox only. */
    static void Mailbox(const helen::script::PinnedWorkerImage& image, PSID sid, const std::string& policy, const std::wstring& mode) {
        helen::script::NativeEventMailbox mailbox;
        std::vector<helen::script::LiveEventContract> contracts;
        contracts.emplace_back(9,std::vector<helen::script::LiveNumberConstraint>{helen::script::LiveNumberConstraint(0,5,true)},
            std::vector<helen::script::LiveNumberConstraint>{helen::script::LiveNumberConstraint(1,8,false),helen::script::LiveNumberConstraint(1,3,true)});
        helen::script::LiveWorkerSupervisor supervisor(mailbox,image,sid,contracts);
        if (mode==L"MailboxBadInit" || mode==L"MailboxThrow") {
            const std::string badSource=mode==L"MailboxBadInit" ? "throw Error('mailbox failure fixture');" :
                "helen.onEvent(()=>{throw Error('mailbox failure fixture');});";
            bool rejected=false;
            try {
                supervisor.Start(badSource);
                if (mode==L"MailboxBadInit") { throw std::runtime_error("Invalid supervisor initialization accepted"); }
                const std::array<double,1> input{3};
                std::uint64_t ticket;
                if (mailbox.TrySubmit(9,input,ticket)!=helen::script::NativeSubmitStatus::Accepted ||
                    WaitForSingleObject(mailbox.StopEvent(),5000)!=WAIT_OBJECT_0 || mailbox.TakeCompletion().has_value()) {
                    throw std::runtime_error("Failed mailbox event was not revoked");
                }
                supervisor.Stop();
            } catch (const std::exception& error) {
                if (std::string(error.what()).find("mailbox failure fixture")==std::string::npos) { throw; }
                rejected=true;
            }
            std::uint64_t ticket=0;
            if (!rejected || supervisor.State()!=helen::script::LiveSupervisorState::Failed ||
                supervisor.FailureMessage().find("mailbox failure fixture")==std::string_view::npos ||
                mailbox.TrySubmit(9,{},ticket)!=helen::script::NativeSubmitStatus::Closed) {
                throw std::runtime_error("Supervisor failed state or immutable error detail missing");
            }
            return;
        }
        if (mode!=L"Mailbox") { throw std::invalid_argument("Unknown mailbox fixture mode"); }
        supervisor.Start(policy+"\nlet calls=0; helen.onEvent((id,v)=>[BatmanPolicy.SubtitlePolicy.Scale(v[0]),++calls]);");
        for (unsigned index=1; index<=3; ++index) {
            std::uint64_t ticket=0;
            const std::array<double,1> input{3};
            if (mailbox.TrySubmit(9,input,ticket)!=helen::script::NativeSubmitStatus::Accepted || ticket!=index) {
                throw std::runtime_error("Nonwaiting mailbox submission failed");
            }
            const HANDLE signals[]{mailbox.CompletionEvent(),mailbox.StopEvent()};
            if (WaitForMultipleObjects(2,signals,FALSE,5000)!=WAIT_OBJECT_0) {
                throw std::runtime_error("Mailbox fixture completion failed: "+std::string(supervisor.FailureMessage()));
            }
            const auto result=mailbox.TakeCompletion();
            if (!result.has_value() || result->Ticket!=ticket || result->Generation!=1 || result->Values().size()!=2 ||
                result->Values()[0]!=4 || result->Values()[1]!=index) { throw std::runtime_error("Mailbox lost worker result or native correlation"); }
        }
        supervisor.Stop();
    }
    /** @brief Evaluates repeated Batman subtitle events or a named terminal rejection, then verifies explicit successful shutdown. */
    static void Run(const helen::script::PinnedWorkerImage& image, PSID sid, const std::string& policy, const std::wstring& mode) {
        if (mode == L"OwnerFailure") { helen::script::tests::OwnerFailureWorkerFixture::Run(image, sid); return; }
        if (mode == L"Graphics") { helen::script::tests::GraphicsWorkerFixture::Run(image, sid, policy); return; }
        if (mode.starts_with(L"Persistent")) { helen::script::tests::PersistentWorkerFixture::Run(image, sid, policy, mode); return; }
        if (mode.starts_with(L"Ini")) { helen::script::tests::IniWorkerFixture::Run(image, sid, mode); return; }
        if (mode == L"Slot" || mode == L"SlotVerified") { Slot(image, sid, policy, mode == L"SlotVerified"); return; }
        if (mode.starts_with(L"Slot")) { SlotRevoke(image, sid, policy, mode); return; }
        if (mode.starts_with(L"Mailbox")) { Mailbox(image,sid,policy,mode); return; }
        std::string source = policy + "\nlet calls=0; helen.onEvent((id,v)=>[BatmanPolicy.SubtitlePolicy.Scale(v[0]),++calls]);";
        std::string expected;
        if (mode == L"Throw") { source = "helen.onEvent(()=>{throw Error('live callback fixture');});"; expected = "live callback fixture"; }
        else if (mode == L"Loop") { source = "helen.onEvent(()=>{while(true){}});"; expected = "interrupted"; }
        else if (mode == L"OutOfRange") { source = "helen.onEvent(()=>[9,1]);"; expected = "numeric constraint"; }
        else if (mode == L"BadInit") { source = "throw Error('live initialization fixture');"; expected = "live initialization fixture"; }
        else if (mode != L"Valid") { throw std::invalid_argument("Unknown live fixture mode"); }
        std::vector<helen::script::LiveEventContract> contracts;
        contracts.emplace_back(9, std::vector<helen::script::LiveNumberConstraint>{helen::script::LiveNumberConstraint(0,5,true)},
            std::vector<helen::script::LiveNumberConstraint>{helen::script::LiveNumberConstraint(1,8,false), helen::script::LiveNumberConstraint(1,3,true)});
        helen::script::PreparedLiveHost host(image, sid, contracts);
        bool rejected = false;
        const std::array<double,1> input{3};
        try {
            host.Initialize(source);
            const auto first = host.Dispatch(9, input);
            if (!expected.empty()) { throw std::runtime_error("Invalid worker fixture was accepted"); }
            if (first != std::vector<double>({4,1}) || host.Dispatch(9,input) != std::vector<double>({4,2})) {
                throw std::runtime_error("Repeated worker events lost state or Batman policy values");
            }
            std::this_thread::sleep_for(std::chrono::seconds(3));
            if (host.Dispatch(9,input) != std::vector<double>({4,3})) { throw std::runtime_error("Worker did not survive an idle period without polling or reinitialization"); }
            host.Close();
        } catch (const std::exception& error) {
            if (expected.empty() || std::string(error.what()).find(expected) == std::string::npos) { throw; }
            rejected = true;
        }
        if (!expected.empty()) {
            if (!rejected) { throw std::runtime_error("Expected terminal worker rejection was not observed"); }
            bool terminal = false;
            try { (void)host.Dispatch(9,input); }
            catch (const std::exception&) { terminal = true; }
            if (!terminal) { throw std::runtime_error("Failed host accepted more events"); }
        }
    }
};
}

/** @brief Loads only explicit fixture inputs, verifies the worker hash before setup, and reports after checked cleanup. */
int wmain(int count, wchar_t** arguments) {
    SetErrorMode(0x8003);
    try {
        if (count != 4) { throw std::invalid_argument("Require policy bundle, approved worker hash and fixture mode"); }
        std::ifstream file(std::filesystem::path(arguments[1]), std::ios::binary);
        std::array<char,65536> source{};
        if (!file) { throw std::runtime_error("Cannot read policy fixture"); }
        file.read(source.data(), source.size());
        if (file.bad() || !file.eof()) { throw std::runtime_error("Policy fixture exceeds its source bound"); }
        std::string hash;
        for (const wchar_t value : std::wstring(arguments[2])) {
            if (value < 0 || value > 127) { throw std::invalid_argument("Worker digest must be ASCII"); }
            hash.push_back(static_cast<char>(value));
        }
        std::array<wchar_t,32768> module{};
        const DWORD length = GetModuleFileNameW(nullptr,module.data(),static_cast<DWORD>(module.size()));
        if (length == 0 || length >= module.size()) { throw std::runtime_error("Fixture executable path unavailable"); }
        helen::script::PinnedWorkerImage image(std::filesystem::path(module.data()).parent_path()/L"HelenLiveWorker.exe",hash);
        helen::sandbox::AppContainerProfile profile;
        helen::sandbox::ScopedFileGrant grant(image.GetPath(),profile.GetSid());
        LiveWorkerIntegrationTests::Run(image,profile.GetSid(),std::string(source.data(),static_cast<std::size_t>(file.gcount())),arguments[3]);
        grant.Close();
        profile.Close();
        std::puts("{\"suite\":\"LiveWorkerIntegration\",\"outcome\":\"Pass\",\"cleanup\":true}");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr,"LIVE_INTEGRATION_FAILURE: %s\n",error.what());
        return 1;
    }
}
