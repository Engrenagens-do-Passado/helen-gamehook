#include <windows.h>
#include <HelenHook/RuntimeValueStore.h>
#include <atomic>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <thread>

/** @brief Runs existing registration, storage-address and snapshot regressions against the same atomic implementation. */
void RunRuntimeValueStoreTests();

namespace {
/** @brief Verifies publication against real stable hook storage, including stale writers and simultaneous readers. */
class RuntimeValuePublicationTests final {
public:
    /** @brief Fails with a console diagnostic naming the violated observable storage invariant. */
    static void Require(bool condition, const char* message) {
        if (!condition) { throw std::runtime_error(message); }
    }
    /** @brief Catches missing publication, wrong-target writes, moved native storage and stale-baseline overwrites. */
    static void Publication() {
        helen::RuntimeValueStore store;
        Require(store.RegisterSlot({"hud.scale", "float32", 1.5}), "Target registration failed");
        Require(store.RegisterSlot({"audio.gain", "float32", 0.75}), "Unrelated registration failed");
        const auto address = store.TryGetAddress("hud.scale");
        Require(store.CompareExchangeDouble("hud.scale", 1.5, 4), "Current baseline was rejected");
        Require(store.TryGetDouble("hud.scale") == 4 && store.TryGetDouble("audio.gain") == 0.75,
            "Publication missed target or wrote unrelated storage");
        Require(address == store.TryGetAddress("hud.scale"), "Publication changed the hook address");
        Require(!store.CompareExchangeDouble("hud.scale", 1.5, 8), "Stale baseline overwrote current storage");
        Require(store.TakeSnapshot().at("hud.scale") == 4, "Snapshot did not read published storage");
        Require(store.GetDebugSlots().at(1).Value == 4, "Debug read did not see published storage");
        const auto snapshot = store.TakeSnapshot();
        Require(store.SetDouble("hud.scale", 2), "Legacy setter rejected valid value");
        store.RestoreSnapshot(snapshot);
        Require(store.TryGetDouble("hud.scale") == 4, "Rollback did not restore published storage");
    }
    /** @brief Catches invalid conversions being silently accepted or rounded baselines matching another value. */
    static void InvalidValues() {
        helen::RuntimeValueStore store;
        Require(store.RegisterSlot({"value", "float32", 1}), "Numeric fixture registration failed");
        const double invalid[]{std::numeric_limits<double>::quiet_NaN(),
            std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity(),
            std::numeric_limits<double>::max(), -std::numeric_limits<double>::max()};
        for (double value : invalid) {
            Require(!store.CompareExchangeDouble("value", 1, value), "Invalid replacement accepted");
            Require(!store.CompareExchangeDouble("value", value, 2), "Invalid baseline accepted");
            Require(store.TryGetDouble("value") == 1, "Invalid numeric request wrote storage");
        }
        Require(!store.CompareExchangeDouble("missing", 1, 2), "Undeclared target accepted");
        Require(store.SetDouble("value", 0.1), "Rounding fixture setup failed");
        Require(!store.CompareExchangeDouble("value", 0.1, 2), "Nonexact baseline was rounded into a match");
        const double actual = store.TryGetDouble("value").value();
        Require(store.CompareExchangeDouble("value", actual, 2), "Actual float32 baseline was rejected");
    }
    /** @brief Attempts one optimistic write from a real thread; the shared success count must have one winner only. */
    static void Write(helen::RuntimeValueStore& store, std::atomic<unsigned>& winners, double value) {
        if (store.CompareExchangeDouble("value", 1, value)) { winners.fetch_add(1); }
    }
    /** @brief Reads until writers finish, recording any value outside the literal permitted publication states. */
    static void Read(const helen::RuntimeValueStore& store, const std::atomic<bool>& finished, std::atomic<bool>& invalid) {
        do {
            const double value = store.TryGetDouble("value").value();
            if (value != 1 && value != 2 && value != 4) { invalid.store(true); }
        } while (!finished.load());
    }
    /** @brief Catches a read-then-write implementation allowing both writers to replace the same expected baseline. */
    static void ConcurrentPublication() {
        for (unsigned iteration = 0; iteration < 100; ++iteration) {
            helen::RuntimeValueStore store;
            Require(store.RegisterSlot({"value", "float32", 1}), "Concurrent registration failed");
            std::atomic<unsigned> winners{0};
            std::atomic<bool> finished{false};
            std::atomic<bool> invalid{false};
            std::thread reader(Read, std::cref(store), std::cref(finished), std::ref(invalid));
            std::thread first(Write, std::ref(store), std::ref(winners), 2);
            std::thread second(Write, std::ref(store), std::ref(winners), 4);
            first.join();
            second.join();
            finished.store(true);
            reader.join();
            Require(winners.load() == 1 && !invalid.load(), "Atomic publication lost single-winner or reader invariant");
        }
    }
};
}

/** @brief Runs the real storage suite with Windows crash dialogs disabled and a machine-readable result. */
int main() {
    SetErrorMode(0x8003);
    try {
        RunRuntimeValueStoreTests();
        RuntimeValuePublicationTests::Publication();
        RuntimeValuePublicationTests::InvalidValues();
        RuntimeValuePublicationTests::ConcurrentPublication();
        std::puts("{\"suite\":\"RuntimeValuePublication\",\"outcome\":\"Pass\"}");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "RUNTIME_PUBLICATION_FAILURE: %s\n", error.what());
        return 1;
    }
}
