#pragma once
#include "NativeHandle.h"
#include <array>
#include <cstddef>
#include <span>
#include <string>

namespace helen::script {
/** @brief Worker-only authenticated synchronous transport; idle reads block its dedicated thread, never a game callback. */
class LiveWorkerClient final {
public:
    /** @brief Verifies its LPAC identity and host PID, initializes once, handles ordered events and exits on explicit close or failure. */
    static int Run(const std::wstring& descriptor);
private:
    /** @brief Opens only the exact local live endpoint and checks the actual server process before accepting any data. */
    static sandbox::NativeHandle Connect(const std::wstring& descriptor);
    /** @brief Reads one exact bounded message; disconnection interrupts idle waiting, while host job ownership bounds worker lifetime. */
    static void Read(HANDLE pipe, std::span<std::byte> bytes);
    /** @brief Writes one exact bounded message on the worker thread; host timeout/termination handles a stalled exchange. */
    static void Write(HANDLE pipe, std::span<const std::byte> bytes);
    /** @brief Receives a bounded source header and exact chunks, rejecting nonzero final padding. */
    static std::string ReadSource(HANDLE pipe, const std::array<std::byte,16>& session);
};
}
