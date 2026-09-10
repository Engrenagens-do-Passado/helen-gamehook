#pragma once
#include <windows.h>
#include <span>
#include <cstddef>
namespace helen::sandbox {
    /** @brief Fixed-budget overlapped pipe operations with bounded cancellation and independently owned buffers. */
    class PipeIo {
    public:
        /** @brief Waits for a client, including the already-connected race. */
        static void Connect(HANDLE pipe);
        /** @brief Reads one exact message, rejecting truncation and extra bytes. */
        static void Read(HANDLE pipe, std::span<std::byte> bytes);
        /** @brief Writes one bounded message and verifies its complete byte count. */
        static void Write(HANDLE pipe, std::span<const std::byte> bytes);
    };
}
