#pragma once
#include "PipeOperation.h"
#include <array>
#include <memory>
#include <mutex>
namespace helen::sandbox {
    /** @brief Bounded process-lifetime ownership for kernel operations that outlive cancellation deadlines. */
    class PipeOperationQueue {
        /** @brief Synchronizes bounded ownership transfers and non-blocking completion collection. */
        std::mutex Mutex;
        /** @brief Slots own deferred buffers and handles until the kernel confirms completion. */
        std::array<std::unique_ptr<PipeOperation>,8> Pending;
        /** @brief Process-lifetime storage deliberately outlives module statics; unfinished kernel I/O must never be freed at shutdown. */
        static PipeOperationQueue& Instance();
    public:
        /** @brief Allocates queue state before submission and reaps only completed operations without waiting. */
        static void Collect();
        /** @brief Transfers unfinished ownership into a slot guaranteed by the shared eight-operation budget. */
        static void Retain(std::unique_ptr<PipeOperation>& operation);
    };
}
