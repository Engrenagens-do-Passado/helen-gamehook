#pragma once
#include "PipeIo.h"
#include "PipeOperationQueue.h"
#include "NativeHandle.h"
#include <array>
#include <chrono>
#include <string>
#include <system_error>

namespace helen::sandbox::tests {
/** @brief Exercises real connected pipe reads against a peer that withholds a response beyond the caller's budget. */
class PipeRequestDeadlineTests final {
public:
    /** @brief Requires prompt timeout, unchanged result bytes, and pre-submission rejection of expired writes. */
    static void Run() {
        const std::wstring name = L"\\\\.\\pipe\\HelenHookProof-RequestDeadline-" + std::to_wstring(GetCurrentProcessId());
        NativeHandle server(CreateNamedPipeW(name.c_str(), PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED | FILE_FLAG_FIRST_PIPE_INSTANCE,
            PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS, 1, 256, 256, 2000, nullptr));
        if (server.Get() == INVALID_HANDLE_VALUE) { throw std::system_error(GetLastError(), std::system_category(), "Deadline server creation"); }
        NativeHandle client(CreateFileW(name.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr));
        if (client.Get() == INVALID_HANDLE_VALUE) { throw std::system_error(GetLastError(), std::system_category(), "Deadline peer connection"); }
        PipeIo::Connect(server.Get());
        const auto start = std::chrono::steady_clock::now();
        const auto deadline = start + std::chrono::milliseconds(40);
        std::array<std::byte, 1> result{std::byte{0x5a}};
        bool timedOut = false;
        try { PipeIo::Read(server.Get(), result, deadline); }
        catch (const std::system_error& error) { timedOut = error.code().value() == ERROR_TIMEOUT; }
        if (!timedOut || result[0] != std::byte{0x5a} || std::chrono::steady_clock::now() - start > std::chrono::seconds(1)) {
            throw std::runtime_error("Read escaped request deadline or published an expired result");
        }
        PipeOperationQueue::Collect();
        timedOut = false;
        try { PipeIo::Write(server.Get(), result, deadline); }
        catch (const std::system_error& error) { timedOut = error.code().value() == ERROR_TIMEOUT; }
        DWORD available = 0;
        if (!PeekNamedPipe(client.Get(), nullptr, 0, nullptr, &available, nullptr) || !timedOut || available != 0) {
            throw std::runtime_error("Expired write submitted bytes or did not report timeout");
        }
    }
};
}
