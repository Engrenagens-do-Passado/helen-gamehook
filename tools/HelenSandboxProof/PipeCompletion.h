#pragma once
#include "PipeOperation.h"
#include <memory>
#include <chrono>
namespace helen::sandbox {
    /** @brief Enforces completion and cancellation deadlines while preserving ownership of unfinished kernel I/O. */
    class PipeCompletion {
    public:
        /** @brief Completes one submission; deferred cancellation transfers the operation away from the caller. */
        static DWORD Finish(std::unique_ptr<PipeOperation>& operation,BOOL immediate,DWORD error);
        /** @brief Bounds completion and cancellation by the caller's existing deadline, retaining any unfinished I/O. */
        static DWORD Finish(std::unique_ptr<PipeOperation>& operation,BOOL immediate,DWORD error,std::chrono::steady_clock::time_point deadline);
    };
}
