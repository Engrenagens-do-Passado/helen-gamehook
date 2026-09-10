#pragma once
#include <windows.h>
#include <utility>
namespace helen::sandbox {
    /** @brief Unique ownership of a Win32 kernel handle; pseudo handles must never be adopted. */
    class NativeHandle {
    private:
        /** @brief Owned handle, or null after ownership has moved. */
        HANDLE Value;
    public:
        /** @brief Adopts a successfully created kernel handle. */
        explicit NativeHandle(HANDLE value) : Value(value) {}
        /** @brief Transfers handle ownership without duplication. */
        NativeHandle(NativeHandle&& other) noexcept : Value(std::exchange(other.Value,nullptr)) {}
        /** @brief Prevents duplicate ownership and double-close. */
        NativeHandle(const NativeHandle&) = delete;
        /** @brief Closes the owned kernel handle. */
        ~NativeHandle() { if (Value && Value!=INVALID_HANDLE_VALUE) { CloseHandle(Value); } }
        /** @brief Exposes a borrowed handle; caller must not close or transfer it. */
        HANDLE Get() const noexcept { return Value; }
        /** @brief Transfers ownership into another RAII owner without closing the handle. */
        HANDLE Release() noexcept { return std::exchange(Value,nullptr); }
    };
}
