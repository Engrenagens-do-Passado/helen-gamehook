#pragma once
#include "PipeOperation.h"
#include <memory>
namespace helen::sandbox {
    /** @brief Enforces completion and cancellation deadlines while preserving ownership of unfinished kernel I/O. */
    class PipeCompletion {
    public:
        /** @brief Completes one submission; deferred cancellation transfers the operation away from the caller. */
        static DWORD Finish(std::unique_ptr<PipeOperation>& operation,BOOL immediate,DWORD error);
    };
}
