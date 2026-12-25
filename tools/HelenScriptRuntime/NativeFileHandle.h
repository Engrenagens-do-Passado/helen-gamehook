#pragma once
#include "NativeFileApi.h"
#include <utility>

namespace helen::script {
/** @brief Unique trusted-file handle whose cleanup bypasses hooked executable imports, including during unwinding under a routing lock. */
class NativeFileHandle final {
private:
    /** @brief Owned native handle, or null after transfer; failed opens remain inspectable as INVALID_HANDLE_VALUE. */
    HANDLE Value;
    /** @brief Already-resolved close function keeps destruction nonthrowing and independent of API initialization. */
    const decltype(&::CloseHandle) Close;
public:
    /** @brief Adopts an open result with the same initialized native API used to open it. */
    NativeFileHandle(HANDLE value, const NativeFileApi& api) noexcept : Value(value), Close(api.Close) {}
    /** @brief Transfers exactly one cleanup responsibility, including when ancestor pins grow their container. */
    NativeFileHandle(NativeFileHandle&& other) noexcept : Value(std::exchange(other.Value, nullptr)), Close(other.Close) {}
    /** @brief Prevents duplicated ownership and double close. */
    NativeFileHandle(const NativeFileHandle&) = delete;
    /** @brief Prevents assigning over an open native resource. */
    NativeFileHandle& operator=(const NativeFileHandle&) = delete;
    /** @brief Releases valid owned handles through the captured export; no routing calls occur during destruction. */
    ~NativeFileHandle() noexcept { if (Value && Value != INVALID_HANDLE_VALUE) { Close(Value); } }
    /** @brief Borrows the handle without transferring cleanup responsibility. */
    HANDLE Get() const noexcept { return Value; }
    /** @brief Transfers ownership to an explicit checked close at successful transaction settlement. */
    HANDLE Release() noexcept { return std::exchange(Value, nullptr); }
};
}
