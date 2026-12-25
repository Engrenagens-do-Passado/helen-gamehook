#pragma once
#include <cstdint>

namespace helen::script {
/** @brief Native-only x86 call wrapper that publishes the exact live outer return slot before an approved synchronous resize. */
class X86AnchoredResize final {
public:
    /** @brief Fixed thiscall ABI whose callee removes five stack arguments. */
    using Resize = void(__thiscall*)(void*,unsigned,unsigned,int,int,int);
    /** @brief Required no-throw callback receives the exact return slot and wrapper code label; false prevents the call. */
    using Publish = bool(__cdecl*)(void*,std::uintptr_t,std::uintptr_t) noexcept;
    /** @brief Required no-throw callback invalidates publication before the native return slot disappears. */
    using Clear = void(__cdecl*)(void*) noexcept;
    /** @brief Calls the prevalidated entry/owner once with x/y=-1 after publication; caller owns context lifetime, input approval and RAII cleanup on native exceptions. */
    static bool Invoke(Resize resize, void* owner, unsigned width, unsigned height, int fullscreen, void* context, Publish publish, Clear clear);
};
}
