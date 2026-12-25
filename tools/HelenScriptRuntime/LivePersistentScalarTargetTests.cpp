#include "LivePersistentScalarTarget.h"
#include <HelenHook/SessionIniOverlay.h>
#include <array>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
/** @brief Exercises approved numeric proposals against real persistent/session files and actual float32 storage. */
class LivePersistentScalarTargetTests final {
public:
    /** @brief Reports an observable file/slot invariant as a console-only failure. */
    static void Require(bool condition, const char* message) { if (!condition) { throw std::runtime_error(message); } }
    /** @brief Writes fixture bytes only under the fresh caller-owned root. */
    static void Write(const std::filesystem::path& path, const std::string& bytes) {
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        file << bytes;
        file.close();
        Require(!file.fail(), "Fixture write failed");
    }
    /** @brief Requires malformed or uncorrelated results to consume authority without changing the original or native scale. */
    static void Reject(helen::script::LivePersistentScalarTarget& target, helen::script::PersistentIniSetting& setting,
        helen::RuntimeValueStore& store, const helen::script::NativeEventPacket& request, std::span<const double> proposal) {
        const auto before = setting.Capture();
        const auto scale = store.TryGetDouble("hud.scale");
        bool rejected = false;
        try { target.Apply(request, proposal); } catch (const std::exception&) { rejected = true; }
        Require(rejected && setting.Capture().Bytes == before.Bytes && store.TryGetDouble("hud.scale") == scale,
            "Rejected persistent proposal changed file or scalar");
        rejected = false;
        try { target.Apply(request, std::array<double, 2>{8, 4}); } catch (const std::exception&) { rejected = true; }
        Require(rejected && !target.IsLocked(), "Rejected proposal retained authority or latched clean state");
    }
    /** @brief A persistent/session failure must occur before scalar publication and must preserve recovery without allowing another operation. */
    static void FailedSave(const std::filesystem::path& root) {
        using namespace helen::script;
        const auto original = root / "failed.ini";
        const std::string baseline = "[HUD]\r\nSize=5\r\n";
        Write(original, baseline);
        helen::FileWriteRoutingService routing(root / "failed-cache", root);
        DWORD error = 0;
        Require(routing.Initialize({{"failed", original, helen::FileWritePolicy::Redirect, helen::FileReadPolicy::Redirected}}, error), "Failure route setup failed");
        const auto overlay = routing.GetRouteDiagnostics().front().OverlayPath;
        Require(CreateHardLinkW((root / "invalid-overlay.ini").c_str(), overlay.c_str(), nullptr) != FALSE, "Failure alias setup failed");
        PersistentIniSetting setting({original}, "HUD", "Size");
        helen::RuntimeValueStore store;
        Require(store.RegisterSlot({"hud.scale", "float32", 1}), "Failure slot setup failed");
        LivePersistentScalarTarget target(setting, routing, store, "hud.scale", 5, 10, 1, 8);
        const NativeEventPacket request(9, 1, 1, {});
        target.Begin(request);
        bool rejected = false;
        try { target.Apply(request, std::array<double, 2>{8, 4}); } catch (const std::exception&) { rejected = true; }
        Require(rejected && setting.Capture().Value == "8" && store.TryGetDouble("hud.scale") == 1 && target.IsLocked(),
            "Failed persistence published a scalar or failed to lock after original mutation");
        Require(target.RecoveryPath().has_value() && helen::SessionIniOverlay::ReadBytes(*target.RecoveryPath()) == baseline,
            "Failed coordinated publication lost recovery baseline");
        target.Cancel();
        rejected = false;
        try { target.Begin(request); } catch (const std::exception&) { rejected = true; }
        Require(rejected && target.IsLocked(), "Cancellation unlocked uncertain persistence");
    }
    /** @brief Checks scalar rounding and signed-zero changes before any persistent mutation is allowed. */
    static void ScalarBoundaries(const std::filesystem::path& root) {
        using namespace helen::script;
        const auto original = root / "boundaries.ini";
        Write(original, "[HUD]\r\nSize=5\r\n");
        helen::FileWriteRoutingService routing(root / "boundary-cache", root);
        DWORD error = 0;
        Require(routing.Initialize({}, error), "Boundary routing setup failed");
        PersistentIniSetting setting({original}, "HUD", "Size");
        helen::RuntimeValueStore store;
        Require(store.RegisterSlot({"hud.scale", "float32", 1}), "Boundary slot setup failed");
        LivePersistentScalarTarget rounding(setting, routing, store, "hud.scale", 5, 10, 0, 1.0000001);
        const NativeEventPacket request(9, 1, 1, {});
        rounding.Begin(request);
        Reject(rounding, setting, store, request, std::array<double, 2>{6, 1.0000001});
        Require(store.SetDouble("hud.scale", -0.0), "Signed-zero baseline setup failed");
        LivePersistentScalarTarget zero(setting, routing, store, "hud.scale", 5, 10, 0, 8);
        zero.Begin(request);
        Require(store.SetDouble("hud.scale", 0.0), "Signed-zero mutation setup failed");
        Reject(zero, setting, store, request, std::array<double, 2>{6, 4});
    }
    /** @brief Checks all six literal subtitle proposals plus stale file/slot, cancellation, shape, bounds and identity refusals. */
    static void Run(const std::filesystem::path& root) {
        using namespace helen::script;
        const auto original = root / "settings.ini";
        Write(original, "[HUD]\r\nSize=5\r\n[Visual]\r\nBloom=True\r\n");
        helen::FileWriteRoutingService routing(root / "cache", root);
        DWORD error = 0;
        Require(routing.Initialize({{"settings", original, helen::FileWritePolicy::Redirect, helen::FileReadPolicy::Redirected}}, error), "Route setup failed");
        helen::SessionIniOverlay overlay(routing, original);
        overlay.Stage(std::vector<helen::IniValueEdit>{{L"Visual", L"Bloom", L"False"}});
        PersistentIniSetting setting({original}, "HUD", "Size");
        helen::RuntimeValueStore store;
        Require(store.RegisterSlot({"hud.scale", "float32", 1}) && store.RegisterSlot({"other", "float32", 3}), "Slot setup failed");
        LivePersistentScalarTarget target(setting, routing, store, "hud.scale", 5, 10, 1, 8);
        const NativeEventPacket request(9, 1, 1, {});
        for (const std::array<double, 2>& proposal : std::array<std::array<double, 2>, 5>{{
            {4, 1}, {11, 1}, {5.5, 1}, {8, 9}, {8, std::numeric_limits<double>::quiet_NaN()}}}) {
            target.Begin(request);
            Reject(target, setting, store, request, proposal);
        }
        target.Begin(request);
        Reject(target, setting, store, request, std::array<double, 1>{8});
        target.Begin(request);
        Reject(target, setting, store, NativeEventPacket(9, 2, 1, {}), std::array<double, 2>{8, 4});
        target.Begin(request);
        Reject(target, setting, store, NativeEventPacket(10, 1, 1, {}), std::array<double, 2>{8, 4});
        target.Begin(request);
        Reject(target, setting, store, NativeEventPacket(9, 1, 2, {}), std::array<double, 2>{8, 4});
        target.Begin(request);
        target.Cancel();
        Reject(target, setting, store, request, std::array<double, 2>{8, 4});
        target.Begin(request);
        Require(store.SetDouble("hud.scale", 2), "Stale scalar setup failed");
        Reject(target, setting, store, request, std::array<double, 2>{8, 4});
        target.Begin(request);
        Write(original, "[HUD]\r\nSize=6\r\n[Visual]\r\nBloom=True\r\n");
        Reject(target, setting, store, request, std::array<double, 2>{8, 4});
        const std::array<double, 6> scales{1, 1.5, 2, 4, 6, 8};
        for (std::size_t index = 0; index < scales.size(); ++index) {
            const NativeEventPacket next(9, index + 2, 1, {});
            target.Begin(next);
            target.Apply(next, std::array<double, 2>{static_cast<double>(index + 5), scales[index]});
            Require(setting.Capture().Value == std::to_string(index + 5) && store.TryGetDouble("hud.scale") == scales[index] &&
                store.TryGetDouble("other") == 3, "Persistent/native values diverged or another slot changed");
        }
        Require(setting.Capture().Bytes.find("Bloom=True") != std::string::npos &&
            helen::SessionIniOverlay::ReadBytes(overlay.RequirePath()).find("Bloom=False") != std::string::npos,
            "Persistent scalar target mixed session and original graphics");
    }
};
}
/** @brief Requires a fresh fixture root and suppresses native error dialogs. */
int wmain(int argc, wchar_t** argv) {
    SetErrorMode(0x8003);
    try {
        if (argc != 2 || !std::filesystem::create_directory(argv[1])) { throw std::invalid_argument("Require a fresh fixture directory"); }
        LivePersistentScalarTargetTests::Run(std::filesystem::absolute(argv[1]));
        LivePersistentScalarTargetTests::FailedSave(std::filesystem::absolute(argv[1]));
        LivePersistentScalarTargetTests::ScalarBoundaries(std::filesystem::absolute(argv[1]));
        std::cout << "LIVE_PERSISTENT_SCALAR_TARGET_PASS\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
