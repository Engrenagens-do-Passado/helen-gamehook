#pragma once
#include <atomic>
#include <stdexcept>
namespace helen::sandbox {
    /** @brief Bounds active and deferred pipe operations together so hostile cancellation cannot grow memory indefinitely. */
    class PipeOperationBudget {
        /** @brief At most eight operation buffers and their kernel handles may be retained in this process. */
        inline static std::atomic<unsigned> Outstanding{0};
    public:
        /** @brief Reserves one operation before any I/O is issued; exhaustion rejects new work. */
        PipeOperationBudget() {
            if (Outstanding.fetch_add(1)>=8) { Outstanding.fetch_sub(1); throw std::runtime_error("Pipe operation ownership budget exhausted"); }
        }
        /** @brief Releases capacity only after the operation storage is no longer needed by the kernel. */
        ~PipeOperationBudget() { Outstanding.fetch_sub(1); }
        /** @brief Prevents duplicate accounting ownership. */
        PipeOperationBudget(const PipeOperationBudget&)=delete;
    };
}
