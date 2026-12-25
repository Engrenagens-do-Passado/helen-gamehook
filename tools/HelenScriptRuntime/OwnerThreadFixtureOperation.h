#pragma once
#include "OwnerThreadOperation.h"
#include <atomic>
#include <chrono>
#include <semaphore>
#include <stdexcept>
#include <windows.h>

namespace helen::script::tests {
/** @brief Real native test operation that records its execution thread and can expose a controlled running-close race. */
class OwnerThreadFixtureOperation final : public OwnerThreadOperation {
public:
    /** @brief This owned test operation performs no uncertain mutation and never locks itself. */
    bool IsLocked() const override { return false; }
    /** @brief Thread on which the operation was constructed and must execute. */
    const DWORD Owner = GetCurrentThreadId();
    /** @brief Counts actual executions, excluding cancelled/stale queue entries. */
    unsigned Calls = 0;
    /** @brief Last copied request value observed by execution. */
    double Value = 0;
    /** @brief Original input retained separately from the worker's proposed value for native preflight. */
    double OriginalValue = 0;
    /** @brief Signals that the deliberate running-close test entered native execution. */
    std::binary_semaphore Started{0};
    /** @brief Releases only the controlled test operation after the submitting thread closes the handoff. */
    std::binary_semaphore Finish{0};
    /** @brief Exercises normal work, exception propagation and a bounded test-only concurrent close rendezvous. */
    NativeEventPacket Execute(const NativeEventPacket& request, std::span<const double> proposal) override {
        if (GetCurrentThreadId() != Owner || request.Values().size() != 1 || proposal.size() != 1) { throw std::runtime_error("Operation executed on wrong thread or with wrong payload"); }
        ++Calls;
        OriginalValue = request.Values()[0];
        Value = proposal[0];
        if (Value == 99) { throw std::runtime_error("fixture operation failure"); }
        if (Value == 88) {
            Started.release();
            if (!Finish.try_acquire_for(std::chrono::seconds(5))) { throw std::runtime_error("Running-close fixture rendezvous expired"); }
        }
        return NativeEventPacket(request.EventId, request.Ticket, request.Generation, std::array<double,1>{Value + 1});
    }
};
}
