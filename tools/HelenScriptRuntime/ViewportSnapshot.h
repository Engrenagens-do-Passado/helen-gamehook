#pragma once
#include "WindowObjectSnapshot.h"
#include <cstdint>
#include <utility>

namespace helen::script {
class X86ViewportBinding;
/** @brief Native-only idle viewport observation; retains the typed owner/window snapshot and normalized display values. */
class ViewportSnapshot final {
    friend class X86ViewportBinding;
private:
    /** @brief Required originating binding must outlive verification of this observation. */
    const X86ViewportBinding& Binding;
public:
    /** @brief Owned bytes and borrowed window identity captured on the initialized engine thread. */
    const WindowObjectSnapshot Object;
    /** @brief Positive engine viewport width, not inferred from the outer window rectangle. */
    const std::uint32_t Width;
    /** @brief Positive engine viewport height, not inferred from the outer window rectangle. */
    const std::uint32_t Height;
    /** @brief Fullscreen bit decoded using the approved native field mask. */
    const bool Fullscreen;
private:
    /** @brief Only the validated native binding can publish an idle display observation. */
    ViewportSnapshot(const X86ViewportBinding& binding, WindowObjectSnapshot object,
        std::uint32_t width, std::uint32_t height, bool fullscreen)
        : Binding(binding), Object(std::move(object)), Width(width), Height(height), Fullscreen(fullscreen) {}
};
}
