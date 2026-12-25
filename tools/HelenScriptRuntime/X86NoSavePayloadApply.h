#pragma once
#include "MainImageCodeBinding.h"
#include "MainImageThreadBinding.h"
#include <span>
#include <thread>

namespace helen::script {
/** @brief Native-only fixed thiscall payload application with an unconditionally zero save flag; success still requires external readback. */
class X86NoSavePayloadApply final {
private:
    /** @brief Approved exact code entry, revalidated before invocation. */
    const MainImageCodeBinding Entry;
    /** @brief Required initialized native engine-thread identity. */
    const MainImageThreadBinding EngineThread;
    /** @brief Main-image location of the inline receiver, never a worker-supplied pointer. */
    const std::uint32_t ReceiverRva;
    /** @brief Minimum complete ordinary writable receiver extent required by the native approval. */
    const std::size_t ReceiverBytes;
    /** @brief Exact approved incoming payload size; no truncated or extended buffers are accepted. */
    const std::size_t PayloadBytes;
    /** @brief Prevents use from any thread other than the constructing native owner. */
    const std::thread::id Owner;
public:
    /** @brief Parses exact bounded native entry/receiver/payload metadata without invoking or resolving game code; refuses non-x86. */
    static X86NoSavePayloadApply Parse(std::string_view json, MainImageThreadBinding engineThread);
    /** @brief Checks input/thread/code/receiver eligibility without invoking engine code, allowing refusal before session staging. */
    void RequireReady(std::span<const std::byte> payload) const;
    /** @brief Calls the fixed ABI once with save=0 after size, thread, code and receiver checks; does not publish success or retry. */
    void Apply(std::span<const std::byte> payload) const;
private:
    /** @brief Retains validated descriptor fields without assuming valid engine lifetime or permitting caller-selected flags. */
    X86NoSavePayloadApply(MainImageCodeBinding entry, MainImageThreadBinding engineThread,
        std::uint32_t receiverRva, std::size_t receiverBytes, std::size_t payloadBytes);
    /** @brief Resolves only the approved complete ordinary writable main-image receiver extent. */
    void* RequireReceiver() const;
    /** @brief Enforces exact input size and construction-thread affinity for preflight and mutation alike. */
    void RequireInput(std::span<const std::byte> payload) const;
};
}
