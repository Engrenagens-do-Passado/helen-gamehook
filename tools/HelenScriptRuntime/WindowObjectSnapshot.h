#pragma once
#include "NativeWindowIdentity.h"
#include <cstddef>
#include <vector>
#include <utility>

namespace helen::script {
class X86WindowObjectBinding;
/** @brief Native-owned typed object bytes and verified window identity from one owner-thread capture; never a script pointer payload. */
class WindowObjectSnapshot final {
    friend class X86WindowObjectBinding;
    friend class X86ViewportResize;
    friend class X86ViewportRefresh;
private:
    /** @brief Required originating binding must outlive this snapshot and any verification. */
    const X86WindowObjectBinding& Binding;
    /** @brief Original object identity is retained only inside trusted native lifetime checks. */
    void* const Object;
    /** @brief Only the validated composition can construct an observation. */
    WindowObjectSnapshot(const X86WindowObjectBinding& binding, void* object, std::vector<std::byte> bytes, NativeWindowIdentity window)
        : Binding(binding), Object(object), Bytes(std::move(bytes)), Window(window) {}
public:
    /** @brief Owned complete object snapshot; later native field reads do not reread a different object. */
    const std::vector<std::byte> Bytes;
    /** @brief Process/thread-validated engine window, borrowed for the enclosing native operation. */
    const NativeWindowIdentity Window;
};
}
