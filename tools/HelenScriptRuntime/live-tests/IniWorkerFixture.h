#pragma once
#include "../LiveIniTarget.h"
#include "../BoundLivePack.h"
#include <HelenHook/RuntimeValueStore.h>
#include <HelenHook/FileWriteRouteResolver.h>
#include "../LiveWorkerSupervisor.h"
#include "GatedProposalTarget.h"
#include <array>
#include <fstream>
#include <stdexcept>

namespace helen::script::tests {
/** @brief Drives actual LPAC results through the production supervisor and session publisher using neutral routed files. */
class IniWorkerFixture final {
public:
    /** @brief Supplies synthetic resource approval only; the fixture separately owns and verifies its real worker image and temporary SID. */
    static std::string ResourceProfile() {
        return R"({"schemaVersion":1,"id":"neutral.live","packId":"neutral","buildId":"retail","source":"scripts/main.js",
"worker":"script-runtime/worker.exe","workerSha256":")" + std::string(64, 'A') + R"(",
"containerName":"HelenHook.Script.0123456789abcdef0123456789abcdef","events":[
{"id":17,"name":"visual.change","inputs":[{"minimum":1,"maximum":1,"integerOnly":true}],
"outputs":[{"minimum":0,"maximum":3,"integerOnly":true},{"minimum":0,"maximum":1,"integerOnly":true},{"minimum":0,"maximum":4,"integerOnly":true}],
"target":{"kind":"session-ini","route":"preferences","allowedMask":3,"fields":[
{"section":"Visual","key":"Enabled","minimum":0,"maximum":1,"format":"boolean"},
{"section":"Visual","key":"AbsentQuality","minimum":1,"maximum":4,"format":"integer"}]}},
{"id":9,"name":"scale.change","inputs":[],"outputs":[{"minimum":1,"maximum":8,"integerOnly":true}],
"target":{"kind":"scalar","slot":"hud.scale","minimum":1,"maximum":8}}
]})";
    }
    /** @brief Verifies publication, deterministic revocation or stale-capture failure without granting filesystem access to the worker. */
    static void Run(const PinnedWorkerImage& image, PSID sid, const std::wstring& mode) {
        const std::filesystem::path root = image.GetPath().parent_path().parent_path() / "ini";
        if (!std::filesystem::create_directory(root)) { throw std::runtime_error("INI fixture directory must be fresh"); }
        const std::filesystem::path original = root / "preferences.ini";
        const std::string before = "[Visual]\r\nEnabled=False\r\n";
        const std::string after = "[Visual]\r\nEnabled=True\r\n";
        std::ofstream file(original, std::ios::binary);
        file << before;
        file.close();
        if (file.fail()) { throw std::runtime_error("INI fixture write failed"); }
        helen::FileWriteRoutingService routing(root / "cache", root);
        DWORD error = 0;
        if (!routing.Initialize({{"preferences", original, helen::FileWritePolicy::Redirect, helen::FileReadPolicy::Redirected}}, error)) {
            throw std::runtime_error("INI fixture route failed");
        }
        helen::SessionIniOverlay overlay(routing, original);
        helen::RuntimeValueStore values;
        if (!values.RegisterSlot({"hud.scale", "float32", 1})) { throw std::runtime_error("INI router slot setup failed"); }
        helen::LoadedBuildPack pack;
        pack.Pack.Id = "neutral";
        pack.Build.Id = "retail";
        pack.Build.LiveScriptIds = {"neutral.live"};
        pack.Build.RuntimeSlots = {{"hud.scale", "float32", 1}};
        pack.Build.FileWriteRoutes = {{"preferences", "game", "preferences.ini", helen::FileWritePolicy::Redirect, helen::FileReadPolicy::Redirected}};
        const helen::FileWriteRouteResolver resolver(root, root);
        auto bound = BoundLivePack::Create(LiveScriptProfile::Parse(ResourceProfile()), pack, values, resolver, &routing);
        GatedProposalTarget gate(bound->Target());
        NativeEventMailbox mailbox;
        LiveWorkerSupervisor supervisor(mailbox, image, sid, bound->Contracts(), &gate);
        supervisor.Start("let calls=0; helen.onEvent((id,v)=>{++calls; return id===17?[v[0],1,0]:[calls*2];});");
        std::uint64_t ticket = 0;
        if (mailbox.TrySubmit(17, std::array<double, 1>{1}, ticket) != NativeSubmitStatus::Accepted) {
            throw std::runtime_error("INI fixture submission failed");
        }
        gate.WaitCaptured();
        if (mode == L"IniCancel") { (void)mailbox.AdvanceGeneration(); }
        else if (mode == L"IniStale") { overlay.Stage(std::vector<helen::IniValueEdit>{{L"Visual", L"Enabled", L"True"}}); }
        else if (mode != L"Ini" && mode != L"IniRouter") { throw std::invalid_argument("Unknown INI fixture mode"); }
        gate.Release();
        gate.WaitFinished();
        if (mode == L"Ini" || mode == L"IniRouter") {
            const HANDLE signals[]{mailbox.CompletionEvent(), mailbox.StopEvent()};
            if (WaitForMultipleObjects(2, signals, FALSE, 5000) != WAIT_OBJECT_0) { throw std::runtime_error("INI completion missing"); }
            const auto result = mailbox.TakeCompletion();
            if (!result || result->Ticket != ticket || result->EventId != 17 || gate.Applications() != 1 || gate.Cancellations() != 0) {
                throw std::runtime_error("INI result was not published after actual file application");
            }
            if (mode == L"IniRouter") {
                if (values.TryGetDouble("hud.scale") != 1 || mailbox.TrySubmit(9, {}, ticket) != NativeSubmitStatus::Accepted ||
                    WaitForMultipleObjects(2, signals, FALSE, 5000) != WAIT_OBJECT_0) {
                    throw std::runtime_error("Independent routed scalar event could not run");
                }
                const auto scalarResult = mailbox.TakeCompletion();
                if (!scalarResult || scalarResult->EventId != 9 || scalarResult->Ticket != ticket ||
                    values.TryGetDouble("hud.scale") != 4 || gate.Applications() != 2) {
                    throw std::runtime_error("Routed events did not share one retained worker or changed the wrong target");
                }
            }
            supervisor.Stop();
        } else if (mode == L"IniStale") {
            if (WaitForSingleObject(mailbox.StopEvent(), 5000) != WAIT_OBJECT_0) { throw std::runtime_error("Stale INI worker remained active"); }
            bool rejected = false;
            try { supervisor.Stop(); }
            catch (const std::exception&) { rejected = true; }
            if (!rejected || supervisor.State() != LiveSupervisorState::Failed || mailbox.TakeCompletion() || gate.Applications() != 0) {
                throw std::runtime_error("Stale INI operation reported success");
            }
        } else {
            if (mailbox.TakeCompletion() || gate.Applications() != 0 || gate.Cancellations() != 1) {
                throw std::runtime_error("Canceled INI operation was applied");
            }
            supervisor.Stop();
        }
        const std::string expected = mode == L"IniCancel" ? before : after;
        if (overlay.ReadBytes(original) != before || overlay.ReadBytes(overlay.RequirePath()) != expected) {
            throw std::runtime_error("Worker changed original INI or violated session publication outcome");
        }
    }
};
}
