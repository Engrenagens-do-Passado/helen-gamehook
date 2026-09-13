#pragma once
#include "NativeHandle.h"
#include <array>
#include <chrono>
#include <cstddef>
#include <string>
#include <string_view>

namespace helen::script {
/** @brief Owns one authenticated, source-and-scalar session inside the restricted startup worker. */
class ScalarSessionClient final {
private:
    /** @brief One absolute deadline covers initial connection acceptance and all input frames. */
    const std::chrono::steady_clock::time_point InputDeadline;
    /** @brief Private non-inherited endpoint; JavaScript never receives the handle or endpoint name. */
    sandbox::NativeHandle Pipe;
    /** @brief Nonzero host-issued identity binds input and terminal output to this invocation. */
    const std::array<std::byte, 16> Session;
    /** @brief Validated UTF-8 source copied before any interpreter evaluation. */
    const std::string Source;
    /** @brief Required finite input scalar; no config key, file path or game pointer accompanies it. */
    const double Input;
    /** @brief Any terminal-send attempt permanently consumes this session, including failed sends. */
    bool Completed = false;
public:
    /** @brief Verifies the worker's LPAC token and expected server PID before accepting source and input. */
    explicit ScalarSessionClient(const std::wstring& argument);
    /** @brief Prevents duplicate owners from sending terminal observations for the same session. */
    ScalarSessionClient(const ScalarSessionClient&) = delete;
    /** @brief Disallows replacement of session-bound native ownership. */
    ScalarSessionClient& operator=(const ScalarSessionClient&) = delete;
    /** @brief Borrows the validated source while the session owner remains alive. */
    const std::string& GetSource() const noexcept;
    /** @brief Returns the immutable numeric input without issuing additional host requests. */
    double GetInput() const noexcept;
    /** @brief Sends exactly one finite proposal under a transport-only deadline; host still validates exit and slot policy. */
    void Complete(double proposal);
    /** @brief Sends one bounded untrusted diagnostic instead of a proposal; it can never authorize a slot commit. */
    void Fail(std::string_view diagnostic);
private:
    /** @brief Opens only the fixed local namespace with anonymous SQOS and authenticates its server. */
    static sandbox::NativeHandle Connect(const std::wstring& argument);
    /** @brief Reads one exact nonzero session identity under the shared input deadline. */
    static std::array<std::byte, 16> ReadSession(HANDLE pipe, std::chrono::steady_clock::time_point deadline);
    /** @brief Reads and validates one bounded source envelope before interpretation is permitted. */
    static std::string ReadSource(HANDLE pipe, std::chrono::steady_clock::time_point deadline);
    /** @brief Reads an input-direction scalar bound to the authenticated session. */
    static double ReadInput(HANDLE pipe, const std::array<std::byte, 16>& session, std::chrono::steady_clock::time_point deadline);
};
}
