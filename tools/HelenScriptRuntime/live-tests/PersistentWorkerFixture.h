#pragma once
#include "../LivePersistentScalarTarget.h"
#include "../LiveWorkerSupervisor.h"
#include "GatedProposalTarget.h"
#include <HelenHook/SessionIniOverlay.h>
#include <array>
#include <fstream>
#include <stdexcept>

namespace helen::script::tests {
/** @brief Drives compiled TypeScript through the real isolated worker and native persistent/scalar target, without granting worker file access. */
class PersistentWorkerFixture final {
public:
    /** @brief Requires an actual fixture observation rather than treating timeouts or absent results as successful rejection. */
    static void Require(bool condition, const char* message) { if (!condition) { throw std::runtime_error(message); } }
    /** @brief Writes only neutral fixture configuration before setup or an explicit stale-baseline test. */
    static void Write(const std::filesystem::path& path, const std::string& bytes) {
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        file << bytes;
        file.close();
        Require(!file.fail(), "Persistent worker fixture write failed");
    }
    /** @brief Waits only in this test harness for correlated completion after the real target has settled both file and slot. */
    static void Completion(NativeEventMailbox& mailbox, std::uint64_t ticket, double font, double scale) {
        const HANDLE events[]{mailbox.CompletionEvent(), mailbox.StopEvent()};
        Require(WaitForMultipleObjects(2, events, FALSE, 5000) == WAIT_OBJECT_0, "Persistent worker completion missing");
        const auto result = mailbox.TakeCompletion();
        Require(result && result->EventId == 23 && result->Ticket == ticket && result->Generation == 1 &&
            result->Values().size() == 2 && result->Values()[0] == font && result->Values()[1] == scale,
            "Persistent worker completion lost correlation or policy output");
    }
    /** @brief Tests all six states or deterministically cancels/changes native baselines before dispatch using a test-only gate. */
    static void Run(const PinnedWorkerImage& image, PSID sid, const std::string& policy, const std::wstring& mode) {
        const auto root = image.GetPath().parent_path().parent_path() / "persistent";
        Require(std::filesystem::create_directory(root), "Persistent worker fixture requires a fresh directory");
        const auto original = root / "settings.ini";
        const std::string before = "[HUD]\r\nSize=5\r\n[Visual]\r\nBloom=True\r\n";
        Write(original, before);
        FileWriteRoutingService routing(root / "cache", root);
        DWORD error = 0;
        Require(routing.Initialize({{"settings", original, FileWritePolicy::Redirect, FileReadPolicy::Redirected}}, error), "Persistent worker route setup failed");
        SessionIniOverlay overlay(routing, original);
        overlay.Stage(std::vector<IniValueEdit>{{L"Visual", L"Bloom", L"False"}});
        const std::string sessionBefore = SessionIniOverlay::ReadBytes(overlay.RequirePath());
        RuntimeValueStore values;
        Require(values.RegisterSlot({"hud.scale", "float32", 1}), "Persistent worker slot setup failed");
        PersistentIniSetting setting({original}, "HUD", "Size");
        LivePersistentScalarTarget target(setting, routing, values, "hud.scale", 5, 10, 1, 8);
        GatedProposalTarget gate(target);
        NativeEventMailbox mailbox;
        const std::vector<LiveEventContract> contracts{LiveEventContract(23,
            {LiveNumberConstraint(0, 5, true)}, {LiveNumberConstraint(5, 10, true), LiveNumberConstraint(1, 8, false)})};
        LiveWorkerSupervisor supervisor(mailbox, image, sid, contracts, &gate);
        supervisor.Start(policy + "\nhelen.onEvent((id,v)=>[BatmanPolicy.SubtitlePolicy.FontSize(v[0]),BatmanPolicy.SubtitlePolicy.Scale(v[0])]);");
        std::uint64_t ticket = 0;
        Require(mailbox.TrySubmit(23, std::array<double, 1>{mode == L"Persistent" ? 0.0 : 3.0}, ticket) == NativeSubmitStatus::Accepted,
            "Persistent worker submission failed");
        gate.WaitCaptured();
        std::string expectedOriginal = before;
        double expectedScale = 1;
        if (mode == L"PersistentCancel") { (void)mailbox.AdvanceGeneration(); }
        else if (mode == L"PersistentSlotStale") { Require(values.SetDouble("hud.scale", 2), "Persistent stale-slot setup failed"); expectedScale = 2; }
        else if (mode == L"PersistentFileStale") {
            expectedOriginal = "[HUD]\r\nSize=6\r\n[Visual]\r\nBloom=True\r\n";
            Write(original, expectedOriginal);
        } else if (mode != L"Persistent") { throw std::invalid_argument("Unknown persistent worker fixture mode"); }
        gate.Release();
        gate.WaitFinished();
        if (mode == L"Persistent") {
            Completion(mailbox, ticket, 5, 1);
            const std::array<double, 6> scales{1, 1.5, 2, 4, 6, 8};
            for (std::size_t index = 1; index < scales.size(); ++index) {
                Require(mailbox.TrySubmit(23, std::array<double, 1>{static_cast<double>(index)}, ticket) == NativeSubmitStatus::Accepted,
                    "Subsequent persistent worker submission failed");
                Completion(mailbox, ticket, static_cast<double>(index + 5), scales[index]);
                Require(setting.Capture().Value == std::to_string(index + 5) && values.TryGetDouble("hud.scale") == scales[index],
                    "Worker completion preceded persistent/native application");
            }
            supervisor.Stop();
            Require(gate.Applications() == 6 && !target.IsLocked() && !target.RecoveryPath().has_value() &&
                setting.Capture().Bytes.find("Bloom=True") != std::string::npos &&
                SessionIniOverlay::ReadBytes(overlay.RequirePath()).find("Bloom=False") != std::string::npos,
                "Persistent worker sequence lost isolation or settlement");
        } else {
            if (mode == L"PersistentCancel") { supervisor.Stop(); }
            else {
                Require(WaitForSingleObject(mailbox.StopEvent(), 5000) == WAIT_OBJECT_0, "Stale persistent worker did not stop");
                bool failed = false;
                try { supervisor.Stop(); } catch (const std::exception&) { failed = true; }
                Require(failed && supervisor.State() == LiveSupervisorState::Failed, "Persistent stale failure was hidden");
            }
            Require(!mailbox.TakeCompletion().has_value() && gate.Applications() == 0 && gate.Cancellations() == 1 &&
                setting.Capture().Bytes == expectedOriginal && values.TryGetDouble("hud.scale") == expectedScale &&
                SessionIniOverlay::ReadBytes(overlay.RequirePath()) == sessionBefore && !target.IsLocked(),
                "Revoked persistent proposal changed file/slot or reported completion");
        }
    }
};
}
