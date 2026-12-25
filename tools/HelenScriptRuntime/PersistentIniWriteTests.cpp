#include "PersistentIniWriter.h"
#include "PersistentIniWrite.h"
#include "ScriptAssetReader.h"
#include <HelenHook/SessionIniOverlay.h>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {
/** @brief Exercises real original/session files and transaction recovery without installing game hooks. */
class PersistentIniWriteTests final {
public:
    /** @brief Reports an observable persistence invariant as a console-only test failure. */
    static void Require(bool condition, const char* message) { if (!condition) { throw std::runtime_error(message); } }
    /** @brief Creates exact bytes in a newly owned fixture directory. */
    static void Write(const std::filesystem::path& path, const std::string& bytes) {
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        file << bytes;
        file.close();
        Require(!file.fail(), "Fixture write failed");
    }
    /** @brief Terminates only this explicitly launched fixture process after saving, bypassing destructors to exercise on-disk crash evidence. */
    [[noreturn]] static void LeavePendingAndTerminate(const std::filesystem::path& root) {
        using namespace helen::script;
        Require(std::filesystem::create_directory(root), "Crash fixture requires a fresh directory");
        const auto original = root / "settings.ini";
        Write(original, "[HUD]\r\nSize=5\r\n");
        helen::FileWriteRoutingService routing(root / "crash-cache", root);
        DWORD error = 0;
        Require(routing.Initialize({}, error), "Crash routing initialization failed");
        PersistentIniSetting setting({original}, "HUD", "Size");
        PersistentIniWriter writer(setting, routing);
        const auto operation = writer.Begin(setting.Capture(), "8");
        Require(writer.RecoveryPath().has_value(), "Crash fixture did not prepare recovery");
        std::cout << "PERSISTENT_RECOVERY_FORCED_EXIT_READY\n" << std::flush;
        TerminateProcess(GetCurrentProcess(), 0);
        throw std::runtime_error("Fixture self-termination unexpectedly returned");
    }
    /** @brief Runs in a separate invocation against prior fixture evidence, proving refusal is disk-backed rather than an in-memory latch. */
    static void VerifyPending(const std::filesystem::path& root) {
        using namespace helen::script;
        const auto original = root / "settings.ini";
        Require(std::filesystem::is_regular_file(PersistentRecoveryRecord::PathForOriginal(original)), "Restart fixture requires existing recovery evidence");
        const std::string before = ScriptAssetReader::ReadConfiguration(original);
        helen::FileWriteRoutingService routing(root / "restart-cache", root);
        DWORD error = 0;
        Require(routing.Initialize({}, error), "Restart routing initialization failed");
        PersistentIniSetting setting({original}, "HUD", "Size");
        PersistentIniWriter writer(setting, routing);
        bool rejected = false;
        try { (void)writer.Begin(setting.Capture(), "10"); } catch (const std::exception&) { rejected = true; }
        Require(rejected && ScriptAssetReader::ReadConfiguration(original) == before, "Fresh process ignored pending recovery or changed its original");
    }
    /** @brief A committed marker distinguishes successful publication followed by cleanup failure from an uncertain attempted write. */
    static void CleanupFailure(const std::filesystem::path& root) {
        using namespace helen::script;
        const auto original = root / "cleanup.ini";
        Write(original, "[HUD]\r\nSize=5\r\n");
        helen::FileWriteRoutingService routing(root / "cleanup-cache", root);
        DWORD error = 0;
        Require(routing.Initialize({}, error), "Cleanup routing initialization failed");
        PersistentIniSetting setting({original}, "HUD", "Size");
        PersistentIniWriter writer(setting, routing);
        auto operation = writer.Begin(setting.Capture(), "8");
        const auto& native = NativeFileApi::Get();
        NativeFileHandle blocker(native.Open(writer.RecoveryPath()->c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr), native);
        Require(blocker.Get() != INVALID_HANDLE_VALUE, "Cleanup failure fixture open failed");
        bool rejected = false;
        try { operation->Complete(); } catch (const std::exception&) { rejected = true; }
        operation.reset();
        Require(rejected && writer.IsLocked() && setting.Capture().Value == "8", "Cleanup failure was hidden or changed the committed value");
        const auto evidence = ScriptAssetReader::ReadConfiguration(PersistentRecoveryRecord::PathForOriginal(original));
        Require(evidence.find("\"phase\":\"committed\"") != std::string::npos &&
            std::filesystem::is_regular_file(*writer.RecoveryPath()), "Cleanup failure did not retain committed-phase evidence and backup");
    }
    /** @brief Malformed/preexisting evidence blocks mutation without becoming an executable path or being overwritten. */
    static void ForeignMarker(const std::filesystem::path& root) {
        using namespace helen::script;
        const auto original = root / "foreign-marker.ini";
        const std::string before = "[HUD]\r\nSize=5\r\n";
        Write(original, before);
        const auto marker = PersistentRecoveryRecord::PathForOriginal(original);
        Write(marker, "foreign or incomplete evidence");
        helen::FileWriteRoutingService routing(root / "foreign-cache", root);
        DWORD error = 0;
        Require(routing.Initialize({}, error), "Foreign-marker routing initialization failed");
        PersistentIniSetting setting({original}, "HUD", "Size");
        PersistentIniWriter writer(setting, routing);
        bool rejected = false;
        try { (void)writer.Begin(setting.Capture(), "8"); } catch (const std::exception&) { rejected = true; }
        Require(rejected && setting.Capture().Bytes == before &&
            ScriptAssetReader::ReadConfiguration(marker) == "foreign or incomplete evidence", "Foreign marker was ignored or overwritten");
    }
    /** @brief Completion must revalidate the saved file before discarding its only verified recovery copy. */
    static void ChangedBeforeCompletion(const std::filesystem::path& root) {
        using namespace helen::script;
        const auto original = root / "changed.ini";
        const std::string baseline = "[HUD]\r\nSize=5\r\n";
        Write(original, baseline);
        helen::FileWriteRoutingService routing(root / "changed-cache", root);
        DWORD error = 0;
        Require(routing.Initialize({}, error), "Empty routing initialization failed");
        PersistentIniSetting setting({original}, "HUD", "Size");
        PersistentIniWriter writer(setting, routing);
        auto operation = writer.Begin(setting.Capture(), "8");
        Write(original, "[HUD]\r\nSize=10\r\n");
        bool rejected = false;
        try { operation->Complete(); } catch (const std::exception&) { rejected = true; }
        Require(rejected, "Changed committed file was accepted and recovery discarded");
        Require(writer.IsLocked(), "Failed completion remained retryable until destruction");
        operation.reset();
        Require(writer.IsLocked() && writer.RecoveryPath().has_value() &&
            ScriptAssetReader::ReadConfiguration(*writer.RecoveryPath()) == baseline, "Failed completion did not retain verified recovery");
    }
    /** @brief A real invalid session file after acquisition must preserve the pre-write original and permanently refuse further writes. */
    static void SynchronizationFailure(const std::filesystem::path& root) {
        using namespace helen::script;
        const auto original = root / "failed-sync.ini";
        const std::string baseline = "[HUD]\r\nSize=5\r\n";
        Write(original, baseline);
        helen::FileWriteRoutingService routing(root / "failed-cache", root);
        DWORD error = 0;
        Require(routing.Initialize({{"failed", original, helen::FileWritePolicy::Redirect, helen::FileReadPolicy::Redirected}}, error), "Failure route initialization failed");
        const auto overlay = routing.GetRouteDiagnostics().front().OverlayPath;
        const auto alias = root / "invalid-overlay-alias.ini";
        Require(CreateHardLinkW(alias.c_str(), overlay.c_str(), nullptr) != FALSE, "Invalid overlay fixture setup failed");
        PersistentIniSetting setting({original}, "HUD", "Size");
        PersistentIniWriter writer(setting, routing);
        bool rejected = false;
        try { (void)writer.Begin(setting.Capture(), "8"); } catch (const std::exception&) { rejected = true; }
        Require(rejected && writer.IsLocked() && writer.RecoveryPath().has_value(), "Uncertain synchronization did not lock and retain recovery");
        Require(ScriptAssetReader::ReadConfiguration(*writer.RecoveryPath()) == baseline, "Synchronization recovery baseline changed");
        Require(setting.Capture().Value == "8", "Synchronization failure test did not reach persistent mutation");
        const HANDLE routed = routing.Open(original, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (routed != INVALID_HANDLE_VALUE) { routing.Close(routed); throw std::runtime_error("Failed synchronization route remained usable"); }
    }
    /** @brief Missing-key upsert and UTF-16 editing work without a session route or invented read defaults. */
    static void Encodings(const std::filesystem::path& root) {
        using namespace helen::script;
        const auto original = root / "unicode.ini";
        const std::string unicode("\xff\xfe[\0H\0U\0D\0]\0\r\0\n\0S\0i\0z\0e\0=\0\x35\0\r\0\n\0", 32);
        Write(original, unicode);
        helen::FileWriteRoutingService routing(root / "unicode-cache", root);
        DWORD error = 0;
        Require(routing.Initialize({}, error), "Unicode routing initialization failed");
        PersistentIniSetting setting({original}, "HUD", "Size");
        PersistentIniWriter writer(setting, routing);
        auto operation = writer.Begin(setting.Capture(), "10");
        operation->Complete();
        operation.reset();
        const auto result = setting.Capture();
        Require(result.Value == "10" && result.Bytes.starts_with(std::string("\xff\xfe", 2)), "Persistent save lost UTF-16 encoding");
        Write(original, "");
        operation = writer.Begin(setting.Capture(), "6");
        operation->Complete();
        operation.reset();
        Require(setting.Capture().Value == "6", "Explicit missing-key upsert did not persist");
    }
    /** @brief Checks two-phase completion, session-key isolation and retained recovery after abandonment. */
    static void Run(const std::filesystem::path& root) {
        using namespace helen::script;
        const auto original = root / "settings.ini";
        Write(original, "[HUD]\r\nSize=5\r\n[Visual]\r\nBloom=True\r\n");
        helen::FileWriteRoutingService routing(root / "cache", root);
        DWORD error = 0;
        Require(routing.Initialize({{"settings", original, helen::FileWritePolicy::Redirect, helen::FileReadPolicy::Redirected}}, error), "Route initialization failed");
        helen::SessionIniOverlay overlay(routing, original);
        overlay.Stage(std::vector<helen::IniValueEdit>{{L"Visual", L"Bloom", L"False"}});
        PersistentIniSetting setting({original}, "HUD", "Size");
        PersistentIniWriter writer(setting, routing);
        const auto initial = setting.Capture();
        bool invalidRejected = false;
        try { (void)writer.Begin(initial, "8\nInjected=1"); } catch (const std::invalid_argument&) { invalidRejected = true; }
        Require(invalidRejected && setting.Capture().Bytes == initial.Bytes && !writer.IsLocked(), "Invalid value mutated or locked the clean writer");
        auto write = writer.Begin(initial, "8");
        Require(setting.Capture().Value == "8", "Persistent key did not change");
        Require(ScriptAssetReader::ReadConfiguration(original).find("Bloom=True") != std::string::npos, "Session setting escaped into original");
        Require(ScriptAssetReader::ReadConfiguration(overlay.RequirePath()).find("Bloom=False") != std::string::npos, "Persistent save erased session-only setting");
        Require(writer.RecoveryPath().has_value() && ScriptAssetReader::ReadConfiguration(*writer.RecoveryPath()) == initial.Bytes, "Verified baseline was not retained until completion");
        const auto recovery = *writer.RecoveryPath();
        write->Complete();
        write.reset();
        Require(!writer.IsLocked() && !writer.RecoveryPath().has_value() && !std::filesystem::exists(recovery), "Completed transaction retained recovery or locked writes");
        bool staleRejected = false;
        try { (void)writer.Begin(initial, "9"); } catch (const std::exception&) { staleRejected = true; }
        Require(staleRejected && !writer.IsLocked() && setting.Capture().Value == "8", "Stale refusal mutated or locked a clean writer");
        const auto beforeAbandon = setting.Capture();
        auto abandoned = writer.Begin(beforeAbandon, "9");
        abandoned.reset();
        Require(writer.IsLocked() && writer.RecoveryPath().has_value(), "Abandoned dependent publication did not lock and retain recovery");
        Require(ScriptAssetReader::ReadConfiguration(*writer.RecoveryPath()) == beforeAbandon.Bytes, "Recovery bytes were not the captured baseline");
        bool lockedRejected = false;
        try { (void)writer.Begin(setting.Capture(), "10"); } catch (const std::exception&) { lockedRejected = true; }
        Require(lockedRejected && setting.Capture().Value == "9", "Locked writer retried persistent mutation");
        PersistentIniWriter restarted(setting, routing);
        bool restartRejected = false;
        try { (void)restarted.Begin(setting.Capture(), "10"); } catch (const std::exception&) { restartRejected = true; }
        Require(restartRejected && setting.Capture().Value == "9", "A new writer ignored unresolved on-disk recovery");
        const auto record = std::filesystem::path(original.wstring() + L".helenhook-recovery.json");
        const std::string evidence = ScriptAssetReader::ReadConfiguration(record);
        Require(evidence.find("\"phase\":\"prepared\"") != std::string::npos &&
            evidence.find("\"baselineSha256\":") != std::string::npos && evidence.find("\"proposedSha256\":") != std::string::npos,
            "Durable recovery record omitted transaction phase or byte provenance");
    }
};
}
/** @brief Requires a fresh caller-owned directory and never displays crash/error dialogs. */
int wmain(int argc, wchar_t** argv) {
    SetErrorMode(0x8003);
    try {
        if (argc == 3 && std::wstring_view(argv[1]) == L"--leave-pending") {
            PersistentIniWriteTests::LeavePendingAndTerminate(std::filesystem::absolute(argv[2]));
        }
        if (argc == 3 && std::wstring_view(argv[1]) == L"--verify-pending") {
            PersistentIniWriteTests::VerifyPending(std::filesystem::absolute(argv[2]));
            std::cout << "PERSISTENT_RECOVERY_RESTART_PASS\n";
            return 0;
        }
        if (argc != 2 || !std::filesystem::create_directory(argv[1])) { throw std::invalid_argument("Require a fresh fixture directory"); }
        PersistentIniWriteTests::Run(std::filesystem::absolute(argv[1]));
        PersistentIniWriteTests::ChangedBeforeCompletion(std::filesystem::absolute(argv[1]));
        PersistentIniWriteTests::SynchronizationFailure(std::filesystem::absolute(argv[1]));
        PersistentIniWriteTests::Encodings(std::filesystem::absolute(argv[1]));
        PersistentIniWriteTests::CleanupFailure(std::filesystem::absolute(argv[1]));
        PersistentIniWriteTests::ForeignMarker(std::filesystem::absolute(argv[1]));
        std::cout << "PERSISTENT_INI_WRITE_PASS\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
