#pragma once
#include "X86ReturnChain.h"
#include <windows.h>

namespace helen::script {
/** @brief Owns one thread-local, once-only native refresh activation; caller retains renderer/device lifetimes and approved return-chain storage. */
class X86RefreshActivation final {
private:
    /** @brief Only the executing thread can see or consume its published native activation. */
    static thread_local X86RefreshActivation* Active;
    /** @brief Required immutable native chain outlives this activation. */
    const X86ReturnChain& Chain;
    /** @brief Borrowed required renderer identity. */
    const std::uintptr_t Renderer;
    /** @brief Borrowed required device identity. */
    const std::uintptr_t Device;
    /** @brief Constructing thread alone may publish, inspect or destroy the activation. */
    const DWORD Owner;
    /** @brief Exact wrapper return-slot address, valid only while published. */
    std::uintptr_t Anchor = 0;
    /** @brief Exact dynamic wrapper return address captured by the assembly caller. */
    std::uintptr_t WrapperReturn = 0;
    /** @brief Publication is one-shot even after normal or exceptional clearing. */
    bool Started = false;
    /** @brief Consumption evidence survives clearing but cannot authorize another operation. */
    bool Consumed = false;
public:
    /** @brief Requires x86, nonzero native identities and no already active refresh on this thread; publishes nothing. */
    X86RefreshActivation(const X86ReturnChain& chain, std::uintptr_t renderer, std::uintptr_t device);
    /** @brief Clears publication during normal return or unwinding; cross-thread destruction is a fatal ownership violation. */
    ~X86RefreshActivation() noexcept;
    /** @brief Prevents relocation or duplication of a published native context. */
    X86RefreshActivation(const X86RefreshActivation&) = delete;
    /** @brief Prevents replacement of active thread-local ownership. */
    X86RefreshActivation& operator=(const X86RefreshActivation&) = delete;
    /** @brief Native wrapper callback; a required live context publishes one in-bounds return slot on its owning thread. */
    static bool __cdecl Publish(void* context, std::uintptr_t anchor, std::uintptr_t wrapperReturn) noexcept;
    /** @brief Native wrapper callback clears only the current thread's matching activation, retaining consumption evidence. */
    static void __cdecl Clear(void* context) noexcept;
    /** @brief Checks active renderer identity without accessing engine memory. */
    static bool ExpectsRenderer(std::uintptr_t renderer) noexcept;
    /** @brief Consumes only once for matching native identities, current-thread stack bounds and the exact anchored return chain. */
    static bool Consume(std::uintptr_t frame, std::uintptr_t renderer, std::uintptr_t device) noexcept;
    /** @brief Reports decision consumption on the owner thread, not successful device reset or settings publication. */
    bool WasConsumed() const;
};
}
