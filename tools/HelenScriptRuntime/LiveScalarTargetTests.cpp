#include "LiveScalarTarget.h"
#include <HelenHook/RuntimeValueStore.h>
#include <windows.h>
#include <array>
#include <cstdio>
#include <limits>
#include <stdexcept>

namespace {
/** @brief Exercises native target authority using actual slot storage and explicit native request identities. */
class LiveScalarTargetTests final {
public:
    /** @brief Converts a violated target invariant to a named console test failure. */
    static void Require(bool value, const char* message) {
        if (!value) { throw std::runtime_error(message); }
    }
    /** @brief Rejects wrong identity or invalid proposals without mutating either declared slot, then refuses replay. */
    static void Reject(std::uint32_t event, std::uint64_t ticket, std::uint64_t generation, std::span<const double> values) {
        helen::RuntimeValueStore store;
        Require(store.RegisterSlot({"hud.scale", "float32", 1.5}), "Target setup failed");
        Require(store.RegisterSlot({"audio.gain", "float32", 0.75}), "Other slot setup failed");
        helen::script::LiveScalarTarget target(store, "hud.scale", 1, 8);
        const helen::script::NativeEventPacket request(9, 1, 1, {});
        target.Begin(request);
        bool rejected = false;
        try { target.Apply(helen::script::NativeEventPacket(event, ticket, generation, {}), values); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected && store.TryGetDouble("hud.scale") == 1.5 && store.TryGetDouble("audio.gain") == 0.75,
            "Invalid proposal was accepted or mutated native storage");
        rejected = false;
        try { target.Apply(request, std::array<double, 1>{4}); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected && store.TryGetDouble("hud.scale") == 1.5, "Rejected target operation permitted retry");
    }
    /** @brief Catches duplicate application, lost baseline checking, missing cancellation and overlapping operations. */
    static void Lifecycle() {
        helen::RuntimeValueStore store;
        Require(store.RegisterSlot({"hud.scale", "float32", 1.5}), "Lifecycle setup failed");
        helen::script::LiveScalarTarget target(store, "hud.scale", 1, 8);
        const helen::script::NativeEventPacket request(9, 1, 1, {});
        bool rejected = false;
        try { target.Apply(request, std::array<double, 1>{4}); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected, "Unsolicited native write accepted");
        target.Begin(request);
        rejected = false;
        try { target.Begin(request); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected, "Overlapping begin accepted");
        target.Apply(request, std::array<double, 1>{4});
        Require(store.TryGetDouble("hud.scale") == 4, "Target did not publish a valid result");
        rejected = false;
        try { target.Apply(request, std::array<double, 1>{8}); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected && store.TryGetDouble("hud.scale") == 4, "Duplicate result overwrote storage");
        target.Begin(request);
        Require(store.SetDouble("hud.scale", 6), "Changed baseline setup failed");
        rejected = false;
        try { target.Apply(request, std::array<double, 1>{8}); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected && store.TryGetDouble("hud.scale") == 6, "Stale worker result overwrote native change");
        target.Begin(request);
        target.Cancel();
        rejected = false;
        try { target.Apply(request, std::array<double, 1>{8}); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected && store.TryGetDouble("hud.scale") == 6, "Canceled result mutated storage");
        target.Begin(helen::script::NativeEventPacket(9, 2, 2, {}));
        target.Apply(helen::script::NativeEventPacket(9, 2, 2, {}), std::array<double, 1>{2});
        Require(store.TryGetDouble("hud.scale") == 2, "New operation could not follow cancellation");
    }
    /** @brief Rejects unbound or unrepresentable authority before a worker may use it. */
    static void Policy(const char* slot, double minimum, double maximum) {
        helen::RuntimeValueStore store;
        Require(store.RegisterSlot({"hud.scale", "float32", 1.5}), "Policy fixture setup failed");
        bool rejected = false;
        try { helen::script::LiveScalarTarget target(store, slot, minimum, maximum); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected && store.TryGetDouble("hud.scale") == 1.5, "Invalid target authority accepted");
    }
    /** @brief Rejects float32 rounding that would escape approved bounds despite a valid double proposal. */
    static void Rounding() {
        helen::RuntimeValueStore store;
        Require(store.RegisterSlot({"value", "float32", 1}), "Rounding fixture setup failed");
        helen::script::LiveScalarTarget target(store, "value", 0, 1.0000001);
        const helen::script::NativeEventPacket request(9, 1, 1, {});
        target.Begin(request);
        bool rejected = false;
        try { target.Apply(request, std::array<double, 1>{1.0000001}); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected && store.TryGetDouble("value") == 1, "Float32 narrowing escaped the host bounds");
    }
    /** @brief Combines hostile identity, numeric, lifecycle and native authority cases with literal expected values. */
    static void Run() {
        Lifecycle();
        Rounding();
        const std::array<double, 1> valid{4};
        Reject(10, 1, 1, valid);
        Reject(9, 2, 1, valid);
        Reject(9, 1, 2, valid);
        Reject(9, 1, 1, {});
        Reject(9, 1, 1, std::array<double, 2>{4, 4});
        for (double value : {0.5, 9.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()}) {
            Reject(9, 1, 1, std::array<double, 1>{value});
        }
        Policy("missing", 1, 8);
        Policy("", 1, 8);
        Policy("hud.scale", 8, 1);
        Policy("hud.scale", 2, 8);
        Policy("hud.scale", 0, 1);
        Policy("hud.scale", std::numeric_limits<double>::quiet_NaN(), 8);
        Policy("hud.scale", 1, std::numeric_limits<double>::infinity());
        Policy("hud.scale", 1, std::numeric_limits<double>::max());
    }
};
}
/** @brief Runs native target tests without Windows crash dialogs. */
int main() {
    SetErrorMode(0x8003);
    try {
        LiveScalarTargetTests::Run();
        std::puts("{\"suite\":\"LiveScalarTarget\",\"outcome\":\"Pass\"}");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "LIVE_SCALAR_TARGET_FAILURE: %s\n", error.what());
        return 1;
    }
}
