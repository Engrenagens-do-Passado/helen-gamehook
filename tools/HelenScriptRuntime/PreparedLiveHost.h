#pragma once
#include "LiveEventSession.h"
#ifdef HELEN_PROTON_WORKER
#include "ProtonChannel.h"
#else
#include "WorkerProcess.h"
#endif
#include "LiveWorkerPrincipal.h"
#include <chrono>
#include <memory>
#include <optional>
#include <string_view>

namespace helen::sandbox { class LocalCapabilityPipe; }
namespace helen::script {
class PinnedWorkerImage;
/** @brief Serialized supervisor-thread owner of a prepared restricted worker; returns admitted proposals, never game mutations. */
class PreparedLiveHost final {
private:
    /** @brief Only explicit successful initialization/exchange/close advances the lifecycle; every failure is terminal. */
    enum class Phase { Created, Initializing, Ready, Exchanging, Closing, Closed, Failed };
    /** @brief Fixed supervisor thread; render/menu callbacks must communicate through a separate native queue. */
    const std::thread::id Owner;
    /** @brief Independently approved image owner must retain its pinned path/hash through worker exit. */
    const PinnedWorkerImage& Image;
    /** @brief Approval supplied by the host, independent of all script input. */
    const LiveWorkerPrincipal Principal;
    /** @brief Immutable host authority declarations, validated by admission before process launch. */
    const std::vector<LiveEventContract> Contracts;
    /** @brief Host-generated identity exists after Initialize begins; never reused for a replacement worker. */
    std::array<std::byte,16> Session{};
#ifdef HELEN_PROTON_WORKER
    /** @brief Linux session transport connects only after the supervisor binds its thread. */
    std::unique_ptr<ProtonChannel> Channel;
#else
    /** @brief Server pipe outlives worker cleanup, permitting bounded cancellation and orderly close. */
    std::unique_ptr<sandbox::LocalCapabilityPipe> Pipe;
    /** @brief Process/job ownership exists only after successful prepared launch; destruction kills an unfinished worker. */
    std::optional<sandbox::WorkerProcess> Worker;
#endif
    /** @brief Admission state exists after contracts and random session identity have been validated. */
    std::unique_ptr<LiveEventSession> Admission;
#ifndef HELEN_PROTON_WORKER
    /** @brief Borrowed authenticated server handle; meaningful only after successful connection. */
    HANDLE Endpoint = nullptr;
#endif
    /** @brief Owner-thread state; failed/closed instances cannot be restarted. */
    Phase State = Phase::Created;
public:
    /** @brief Captures required approved resources and contracts without starting a process or creating a profile. */
    PreparedLiveHost(const PinnedWorkerImage& image, LiveWorkerPrincipal principal, std::vector<LiveEventContract> contracts);
    /** @brief Releases admission then owned worker/job before the pipe; callers use Close for verified graceful shutdown. */
    ~PreparedLiveHost();
    /** @brief Worker, pipe and sequence ownership cannot be duplicated. */
    PreparedLiveHost(const PreparedLiveHost&) = delete;
    /** @brief Prevents replacing an active worker/session with another owner. */
    PreparedLiveHost& operator=(const PreparedLiveHost&) = delete;
    /** @brief Starts once, authenticates both sides, sends bounded source and requires successful worker initialization. */
    void Initialize(std::string_view source);
    /** @brief Exchanges one host-approved event under a bounded deadline; caller must separately validate native resource generations. */
    std::vector<double> Dispatch(std::uint32_t eventId, std::span<const double> values);
    /** @brief Revokes further admission, checks close acknowledgement and independently verifies process exit zero. */
    void Close();
    /** @brief Borrows the retained worker's waitable process handle only on the ready supervisor thread; never expose it to scripts. */
    HANDLE WorkerExitEvent() const;
private:
    /** @brief Rejects foreign-thread calls before examining any mutable lifecycle state. */
    void RequireOwner() const;
    /** @brief Requires the retained exact worker process to still be alive before admitting a nonterminal reply. */
    void RequireAlive() const;
    /** @brief Permanently revokes admission and terminates/joins only the owned worker; cleanup failure remains visible. */
    void Abort();
    /** @brief Writes one packet using the selected platform transport and the caller's absolute deadline. */
    void Write(std::span<const std::byte> wire, std::chrono::steady_clock::time_point deadline);
    /** @brief Reads an exact bounded reply and raises validated untrusted failure diagnostics before any numeric admission. */
    std::array<std::byte,LiveEventCodec::WireSize> ReadReply(std::uint64_t sequence,
        std::chrono::steady_clock::time_point deadline);
};
}
