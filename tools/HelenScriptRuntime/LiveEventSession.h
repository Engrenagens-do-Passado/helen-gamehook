#pragma once
#include "LiveEventCodec.h"
#include "LiveEventContract.h"
#include <optional>
#include <thread>

namespace helen::script {
/** @brief Owner-thread admission gate for one worker domain; consumes matching proposals once and never executes native mutations. */
class LiveEventSession final {
private:
    /** @brief Immutable thread ownership; foreign calls fail before any mutable session state is touched. */
    const std::thread::id Owner;
    /** @brief Host-generated nonzero identity unique to this worker lifetime. */
    const std::array<std::byte,16> Session;
    /** @brief Fixed host-approved operations, bounded and duplicate-free at construction. */
    const std::vector<LiveEventContract> Contracts;
    /** @brief Last issued sequence; zero denotes no previous operation and is never placed on the wire. */
    std::uint64_t Sequence = 0;
    /** @brief Contract index exists only while exactly one operation is outstanding. */
    std::optional<std::size_t> PendingContract;
    /** @brief Sticky revocation after close, malformed input, replay or any owner-thread protocol error. */
    bool Closed = false;
public:
    /** @brief Requires a nonzero session and one through thirty-two distinct host event contracts. */
    LiveEventSession(std::array<std::byte,16> session, std::vector<LiveEventContract> contracts);
    /** @brief A session's sequence and pending operation must never be duplicated. */
    LiveEventSession(const LiveEventSession&) = delete;
    /** @brief Prevents replacing active ownership or resetting operation sequence. */
    LiveEventSession& operator=(const LiveEventSession&) = delete;
    /** @brief Session ownership remains on its construction thread and address. */
    LiveEventSession(LiveEventSession&&) = delete;
    /** @brief Prevents transfer of an outstanding request into another lifetime. */
    LiveEventSession& operator=(LiveEventSession&&) = delete;
    /** @brief Admits one exact approved event and allocates its next sequence; overlap or invalid input closes the session. */
    std::array<std::byte,LiveEventCodec::WireSize> Begin(std::uint32_t id, std::span<const double> values);
    /** @brief Consumes the matching proposal after full output validation; stale, unsolicited or malformed frames revoke the session. */
    std::vector<double> Complete(std::span<const std::byte> wire);
    /** @brief Permanently revokes the session and any outstanding operation, without publishing a result. */
    void Close();
    /** @brief Returns the last issued sequence for trusted lifecycle/error correlation, without opening or authorizing an operation. */
    std::uint64_t CurrentSequence() const;
private:
    /** @brief Enforces thread ownership before examining mutable operation state. */
    void RequireOwner() const;
    /** @brief Selects only a prevalidated host-owned event; unknown identifiers do not create capabilities. */
    std::size_t FindContract(std::uint32_t id) const;
};
}
