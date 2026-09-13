#include <windows.h>
#include <HelenHook/RuntimeValueStore.h>
#include <HelenHook/StartupScalarCommit.h>
#include <cstdio>
#include <limits>
#include <stdexcept>

namespace {
/** @brief Exercises proposal commits against real hook-consumable slot storage, not a mocked write callback. */
class StartupScalarCommitTests final {
public:
    /** @brief Reports a named violated storage or transaction invariant as a console-only test failure. */
    static void Require(bool condition, const char* message) {
        if (!condition) { throw std::runtime_error(message); }
    }
    /** @brief Requires rejection to leave both the chosen slot and an unrelated slot unchanged. */
    static void Reject(double proposal) {
        helen::RuntimeValueStore store;
        Require(store.RegisterSlot({"hud.scale", "float32", 1.5}), "Target registration failed");
        Require(store.RegisterSlot({"audio.gain", "float32", 0.75}), "Unrelated registration failed");
        helen::StartupScalarCommit transaction(store, "hud.scale", 1.0, 8.0);
        bool rejected = false;
        try { transaction.Commit(proposal); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected && store.TryGetDouble("hud.scale") == 1.5 && store.TryGetDouble("audio.gain") == 0.75,
            "Invalid proposal mutated storage or was accepted");
        rejected = false;
        try { transaction.Commit(2.0); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected && store.TryGetDouble("hud.scale") == 1.5, "Rejected transaction allowed a retry");
    }
    /** @brief Rejects unusable host policies before any worker can receive startup authority. */
    static void RejectPolicy(const char* slotId, double minimum, double maximum) {
        helen::RuntimeValueStore store;
        Require(store.RegisterSlot({"hud.scale", "float32", 1.5}), "Policy target registration failed");
        bool rejected = false;
        try { helen::StartupScalarCommit transaction(store, slotId, minimum, maximum); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected && store.TryGetDouble("hud.scale") == 1.5, "Invalid startup policy was accepted or mutated storage");
    }
    /** @brief Requires float32 narrowing to preserve the approved bounds as well as the original double proposal. */
    static void RejectRoundedValue(double initial, double minimum, double maximum, double proposal) {
        helen::RuntimeValueStore store;
        Require(store.RegisterSlot({"bounded", "float32", initial}), "Rounding target registration failed");
        helen::StartupScalarCommit transaction(store, "bounded", minimum, maximum);
        bool rejected = false;
        try { transaction.Commit(proposal); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected && store.TryGetDouble("bounded") == initial, "Float32 rounding escaped the approved bounds");
    }
    /** @brief Checks real native storage mutation, one-shot behavior, stale-state refusal and hostile numeric results. */
    static void Run() {
        helen::RuntimeValueStore store;
        Require(store.RegisterSlot({"hud.scale", "float32", 1.5}), "Target registration failed");
        Require(store.RegisterSlot({"audio.gain", "float32", 0.75}), "Unrelated registration failed");
        helen::StartupScalarCommit transaction(store, "hud.scale", 1.0, 8.0);
        transaction.Commit(2.0);
        Require(store.TryGetDouble("hud.scale") == 2.0 && store.TryGetDouble("audio.gain") == 0.75,
            "Script proposal did not update only the approved native slot");
        bool rejected = false;
        try { transaction.Commit(4.0); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected && store.TryGetDouble("hud.scale") == 2.0, "Terminal transaction accepted another proposal");
        helen::StartupScalarCommit stale(store, "hud.scale", 1.0, 8.0);
        Require(store.SetDouble("hud.scale", 3.0), "Stale-state test setup failed");
        rejected = false;
        try { stale.Commit(4.0); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected && store.TryGetDouble("hud.scale") == 3.0, "Stale proposal overwrote newer startup state");
        Reject(0.5);
        Reject(9.0);
        Reject(std::numeric_limits<double>::quiet_NaN());
        Reject(std::numeric_limits<double>::infinity());
        Reject(-std::numeric_limits<double>::infinity());
        RejectPolicy("", 1.0, 8.0);
        RejectPolicy("missing", 1.0, 8.0);
        RejectPolicy("hud.scale", 8.0, 1.0);
        RejectPolicy("hud.scale", std::numeric_limits<double>::quiet_NaN(), 8.0);
        RejectPolicy("hud.scale", 1.0, std::numeric_limits<double>::quiet_NaN());
        RejectPolicy("hud.scale", -std::numeric_limits<double>::infinity(), 8.0);
        RejectPolicy("hud.scale", 1.0, std::numeric_limits<double>::infinity());
        RejectPolicy("hud.scale", 1.0, std::numeric_limits<double>::max());
        RejectPolicy("hud.scale", -std::numeric_limits<double>::max(), 8.0);
        RejectPolicy("hud.scale", 2.0, 8.0);
        RejectPolicy("hud.scale", 0.0, 1.0);
        helen::StartupScalarCommit lower(store, "audio.gain", 0.0, 1.0);
        lower.Commit(0.0);
        helen::StartupScalarCommit upper(store, "audio.gain", 0.0, 1.0);
        upper.Commit(1.0);
        Require(store.TryGetDouble("audio.gain") == 1.0, "Inclusive bounds did not work on another slot");
        RejectRoundedValue(1.0, 0.0, 1.0000001, 1.0000001);
        RejectRoundedValue(1.5, 1.00000003, 2.0, 1.00000003);
    }
};
}

/** @brief Runs startup scalar storage tests with crash dialogs disabled and explicit nonzero failure status. */
int main() {
    SetErrorMode(0x8003);
    try {
        StartupScalarCommitTests::Run();
        std::puts("{\"suite\":\"StartupScalarCommit\",\"outcome\":\"Pass\"}");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "STARTUP_SCALAR_FAILURE: %s\n", error.what());
        return 1;
    }
}
