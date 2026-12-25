#pragma once
#include "NativeHandle.h"
#include <array>
#include <stdexcept>
#include <string>

namespace helen::script::tests {
/** @brief Owns a suspended copy of the test executable so worker-exit tests observe a real process handle. */
class OwnerThreadExitFixture final {
private:
    /** @brief Exact fixture process handle, never a process found by name or an unrelated PID. */
    sandbox::NativeHandle Process;
    /** @brief Suspended primary thread resumed only by Exit. */
    sandbox::NativeHandle Thread;
    /** @brief Adopts both successfully created handles before any later operation can throw. */
    explicit OwnerThreadExitFixture(const PROCESS_INFORMATION& info) : Process(info.hProcess), Thread(info.hThread) {}
    /** @brief Creates the current test executable in its immediate-exit child mode, hidden and initially suspended. */
    static PROCESS_INFORMATION Create() {
        std::array<wchar_t, 32768> path{};
        const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        if (length == 0 || length >= path.size()) { throw std::runtime_error("Exit fixture executable path unavailable"); }
        std::wstring command = L"\"" + std::wstring(path.data(), length) + L"\" --worker-exit-fixture";
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION info{};
        if (!CreateProcessW(path.data(), command.data(), nullptr, nullptr, FALSE, CREATE_SUSPENDED | CREATE_NO_WINDOW,
            nullptr, nullptr, &startup, &info)) { throw std::runtime_error("Exit fixture process creation failed"); }
        return info;
    }
public:
    /** @brief Creates one owned inert child with no inherited handles or external effects. */
    OwnerThreadExitFixture() : OwnerThreadExitFixture(Create()) {}
    /** @brief Ensures only this exact owned child is stopped if a test fails before resume. */
    ~OwnerThreadExitFixture() {
        if (WaitForSingleObject(Process.Get(), 0) == WAIT_TIMEOUT) {
            if (!TerminateProcess(Process.Get(), 1) || WaitForSingleObject(Process.Get(), 5000) != WAIT_OBJECT_0) { std::terminate(); }
        }
    }
    /** @brief Borrows the real process-exit signal for native wait integration. */
    HANDLE Handle() const noexcept { return Process.Get(); }
    /** @brief Resumes the child into normal immediate termination and requires its exit to become observable. */
    void Exit() {
        if (ResumeThread(Thread.Get()) == static_cast<DWORD>(-1) || WaitForSingleObject(Process.Get(), 5000) != WAIT_OBJECT_0) {
            throw std::runtime_error("Exit fixture did not terminate");
        }
    }
};
}
