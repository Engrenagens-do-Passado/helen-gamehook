#pragma once
#include "NativeHandle.h"
#include "PipeOperationBudget.h"
#include <array>
#include <span>
namespace helen::sandbox {
    /** @brief Heap-owned I/O storage and duplicated endpoint survive caller timeout without dangling kernel pointers. */
    class PipeOperation {
        /** @brief Owns one slot for the full lifetime, including deferred completion. */
        PipeOperationBudget Budget;
        /** @brief Independent endpoint ownership prevents caller teardown from invalidating the pending operation. */
        NativeHandle Pipe;
        /** @brief Dedicated completion event; remains alive together with OVERLAPPED storage. */
        NativeHandle Event;
        /** @brief Fixed maximum payload prevents attacker-controlled allocation size. */
        std::array<std::byte,4096> Buffer{};
        /** @brief Native state remains address-stable until kernel completion. */
        OVERLAPPED Operation{};
    public:
        /** @brief Duplicates only the trusted pipe handle within this process, never into the worker. */
        explicit PipeOperation(HANDLE pipe);
        /** @brief Exposes owned mutable storage only to the trusted transport implementation. */
        std::span<std::byte> Bytes() noexcept;
        /** @brief Returns stable overlapped state for one operation only. */
        OVERLAPPED& State() noexcept;
        /** @brief Returns the borrowed duplicated endpoint handle. */
        HANDLE Handle() const noexcept;
        /** @brief Returns the owned completion event for non-blocking reaping. */
        HANDLE CompletionEvent() const noexcept;
    };
}
