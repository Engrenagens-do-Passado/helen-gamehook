#include "LiveProposalRouter.h"
#include "LiveScalarTarget.h"
#include <HelenHook/RuntimeValueStore.h>
#include <windows.h>
#include <array>
#include <iostream>
#include <stdexcept>

namespace {
/** @brief Exercises routing against real atomic slots so an incorrect target choice has observable native consequences. */
class LiveProposalRouterTests final {
public:
    /** @brief Fails the console fixture on an authority or state mismatch. */
    static void Require(bool condition, const char* message) { if (!condition) { throw std::runtime_error(message); } }
    /** @brief Verifies each admitted event mutates only its assigned native target and every rejected operation consumes its capture. */
    static void Run() {
        using namespace helen::script;
        helen::RuntimeValueStore store;
        Require(store.RegisterSlot({"hud.scale", "float32", 1}) && store.RegisterSlot({"audio.gain", "float32", 2}), "Slot setup failed");
        LiveScalarTarget hud(store, "hud.scale", 1, 8);
        LiveScalarTarget audio(store, "audio.gain", 1, 4);
        LiveProposalRouter router({{9, hud}, {17, audio}});
        const NativeEventPacket first(9, 1, 1, {});
        const NativeEventPacket second(17, 2, 1, {});
        router.Begin(first);
        router.Apply(first, std::array<double, 1>{4});
        Require(store.TryGetDouble("hud.scale") == 4 && store.TryGetDouble("audio.gain") == 2, "First event changed wrong target");
        router.Begin(second);
        router.Apply(second, std::array<double, 1>{3});
        Require(store.TryGetDouble("hud.scale") == 4 && store.TryGetDouble("audio.gain") == 3, "Second event changed wrong target");
        router.Begin(first);
        bool rejected = false;
        try { router.Begin(second); } catch (const std::logic_error&) { rejected = true; }
        Require(rejected, "Overlapping operation replaced the active target");
        rejected = false;
        try { router.Apply(second, std::array<double, 1>{1}); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected && store.TryGetDouble("hud.scale") == 4 && store.TryGetDouble("audio.gain") == 3, "Mismatched native identity switched targets");
        // Successful recapture proves refusal also cleared the actual target, not just the router's bookkeeping.
        router.Begin(first);
        router.Cancel();
        router.Begin(first);
        rejected = false;
        try { router.Apply(first, std::array<double, 1>{9}); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected, "Target range rejection was hidden");
        router.Begin(first);
        router.Apply(first, std::array<double, 1>{6});
        rejected = false;
        try { router.Apply(first, std::array<double, 1>{1}); } catch (const std::logic_error&) { rejected = true; }
        Require(rejected && store.TryGetDouble("hud.scale") == 6, "Replay retained native authority");
        rejected = false;
        try { router.Begin(NativeEventPacket(99, 3, 1, {})); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected, "Unknown native event admitted");
        for (const auto& bindings : std::vector<std::vector<LiveProposalBinding>>{{}, {{0, hud}}, {{9, hud}, {9, audio}}}) {
            rejected = false;
            try { LiveProposalRouter invalid(bindings); } catch (const std::invalid_argument&) { rejected = true; }
            Require(rejected, "Invalid or ambiguous route table accepted");
        }
        std::vector<LiveProposalBinding> maximum;
        for (std::uint32_t id = 1; id <= 32; ++id) { maximum.push_back({id, hud}); }
        {
            LiveProposalRouter bounded(maximum);
            const NativeEventPacket last(32, 100, 1, {});
            bounded.Begin(last);
            bounded.Apply(last, std::array<double, 1>{8});
            Require(store.TryGetDouble("hud.scale") == 8, "Exact route budget failed to dispatch final entry");
        }
        maximum.push_back({33, hud});
        rejected = false;
        try { LiveProposalRouter excess(maximum); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected, "Router exceeded its fixed lookup budget");
    }
};
}
/** @brief Runs real target routing with native crash dialogs suppressed. */
int main() {
    SetErrorMode(0x8003);
    try { LiveProposalRouterTests::Run(); std::cout << "LIVE_PROPOSAL_ROUTER_PASS\n"; return 0; }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
