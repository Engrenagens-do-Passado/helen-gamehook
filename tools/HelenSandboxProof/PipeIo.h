#pragma once
#include <windows.h>
#include <span>
#include <cstddef>
#include <chrono>
namespace helen::sandbox {
    /** @brief Fixed-budget overlapped pipe operations with bounded cancellation and independently owned buffers. */
    class PipeIo {
    public:
        /** @brief Waits for a client, including the already-connected race. */
        static void Connect(HANDLE pipe);
        /** @brief Reads one exact message, rejecting truncation and extra bytes. */
        static void Read(HANDLE pipe, std::span<std::byte> bytes);
        /** @brief Reads within the caller's absolute deadline, including cancellation and result acceptance. */
        static void Read(HANDLE pipe, std::span<std::byte> bytes, std::chrono::steady_clock::time_point deadline);
        /** @brief Writes one bounded message and verifies its complete byte count. */
        static void Write(HANDLE pipe, std::span<const std::byte> bytes);
        /** @brief Writes within the same absolute request deadline, without restarting a fresh timeout. */
        static void Write(HANDLE pipe, std::span<const std::byte> bytes, std::chrono::steady_clock::time_point deadline);
    };
}
