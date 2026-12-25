#pragma once
#include <winsock2.h>
#include <chrono>
#include <span>
#include <string_view>

namespace helen::script {
/** @brief Owns one supervisor-thread channel to the Linux launcher. The sandbox receives only pipe data. */
class ProtonChannel final {
private:
    /** @brief One absolute deadline covers all partial reads and writes in an exchange. */
    using Deadline = std::chrono::steady_clock::time_point;
    /** @brief Nonblocking IPv4 socket restricted to the launcher's loopback address. */
    SOCKET Connection = INVALID_SOCKET;
    /** @brief FD_CLOSE notification shared with the existing live supervisor wait set. */
    WSAEVENT Disconnected = WSA_INVALID_EVENT;
public:
    /** @brief Balances Winsock ownership independently of the game's networking state. */
    ProtonChannel();
    /** @brief Disconnecting also revokes this session's isolated child at the launcher. */
    ~ProtonChannel();
    /** @brief Socket and event ownership cannot be copied. */
    ProtonChannel(const ProtonChannel&) = delete;
    /** @brief An active connection cannot be replaced. */
    ProtonChannel& operator=(const ProtonChannel&) = delete;
    /** @brief Returns a borrowed, level-triggered terminal event for the supervisor. */
    HANDLE ExitEvent() const;
    /** @brief Authenticates both launch participants and verifies the sealed worker identity before sending source. */
    void Open(std::string_view digest, Deadline deadline);
    /** @brief Transfers an entire packet or fails the session before accepting any partial result. */
    void Write(std::span<const std::byte> bytes, Deadline deadline);
    /** @brief Consumes exactly the requested record without restarting the timeout. */
    void Read(std::span<std::byte> bytes, Deadline deadline);
    /** @brief Requires the launcher's successful child exit indication after a valid close reply. */
    void ConfirmExit(Deadline deadline);
private:
    /** @brief Waits for the requested socket direction, handling connection failures and expiration. */
    void Wait(bool writing, Deadline deadline) const;
};
}
