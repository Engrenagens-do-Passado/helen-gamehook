#pragma once
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <thread>
#include <vector>
#include <stdexcept>
namespace helen::sandbox::tests {
    /** @brief Bounded CPU-consuming native fixture exercises job policy beyond a sleeping worker. */
    class NativeCpuProbe {
        /** @brief Burns CPU only until the shared monotonic deadline, with no I/O or allocations in the loop. */
        static void Burn(ULONGLONG deadline) {
            while (GetTickCount64()<deadline) { std::atomic_signal_fence(std::memory_order_seq_cst); }
        }
    public:
        /** @brief Starts at most 32 threads for 1.5 seconds and joins every created thread through RAII. */
        static DWORD Run() {
            const DWORD processors=GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
            if (processors==0) { throw std::runtime_error("CPU fixture processor count unavailable"); }
            const ULONGLONG deadline=GetTickCount64()+1500;
            std::vector<std::jthread> threads;
            for (DWORD index=0;index<std::min<DWORD>(processors,32);++index) { threads.emplace_back(Burn,deadline); }
            return ERROR_SUCCESS;
        }
    };
}
