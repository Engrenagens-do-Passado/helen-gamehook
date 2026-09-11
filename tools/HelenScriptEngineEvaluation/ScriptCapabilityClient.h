#pragma once
#include "NativeHandle.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <chrono>

namespace helen::sandbox {
/** @brief Owns an authenticated source-delivery session and one read-only request; exposes no endpoint to JavaScript. */
class ScriptCapabilityClient final {
private:
    /** @brief Non-inherited endpoint remains owned for both source delivery and the capability reply. */
    NativeHandle Pipe;
    /** @brief Supervisor-issued identity binds requests to this live session. */
    std::array<std::byte, 16> Session{};
    /** @brief Validated, bounded UTF-8 copied from the supervisor's source envelope. */
    std::string Source;
    /** @brief Prevents replay or automatic retries after either success or failure. */
    bool Consumed = false;
    /** @brief Permanently closes capability access before the first terminal-report send is attempted. */
    bool Completed = false;
public:
    /** @brief Authenticates the expected supervisor and validates source before any script can execute. */
    explicit ScriptCapabilityClient(const std::wstring& argument);
    /** @brief Prevents multiple owners from issuing requests using one session. */
    ScriptCapabilityClient(const ScriptCapabilityClient&) = delete;
    /** @brief Returns the immutable source copy, whose lifetime is bounded by this session owner. */
    const std::string& GetSource() const noexcept;
    /** @brief Consumes one request and shares the engine's absolute deadline across write, read and result acceptance. */
    std::uint32_t ReadSnapshot(std::chrono::steady_clock::time_point deadline);
    /** @brief Sends one terminal observation under a fresh transport-only budget; empty diagnostic means fixture success. */
    void Complete(std::string_view diagnostic);
private:
    /** @brief Validates a source-mode launch descriptor, opens only the local proof namespace, and verifies server PID. */
    static NativeHandle Connect(const std::wstring& argument);
};
}
