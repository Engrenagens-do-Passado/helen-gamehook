#pragma once
#include "X86WindowObjectBinding.h"
#include "ViewportSnapshot.h"
#include <string_view>

namespace helen::script {
/** @brief Combines declared native viewport type, window and idle/display fields without engine calls, timers or game-specific offsets. */
class X86ViewportBinding final {
private:
    /** @brief Required owner/type/window resolver must outlive this binding and its snapshots. */
    const X86WindowObjectBinding& Window;
    /** @brief Approved secondary interface type checked on baseline and fresh object bytes. */
    const X86VtableBinding SecondaryType;
    /** @brief Byte offset of the complete secondary vtable header within the approved object. */
    const std::size_t SecondaryOffset;
    /** @brief Declared field identity for positive viewport width. */
    const std::uint32_t WidthField;
    /** @brief Declared field identity for positive viewport height. */
    const std::uint32_t HeightField;
    /** @brief Declared field containing native fullscreen flags. */
    const std::uint32_t FlagsField;
    /** @brief Exactly one approved fullscreen bit; other engine flags remain uninterpreted. */
    const std::uint32_t FullscreenMask;
    /** @brief Declared child pointer field that must be zero for a top-level viewport. */
    const std::uint32_t ChildField;
    /** @brief Declared busy flag field that must be zero before an operation. */
    const std::uint32_t BusyField;
public:
    /** @brief Parses exact bounded role metadata and validates fields/extent without accessing engine state. */
    static X86ViewportBinding Parse(const X86WindowObjectBinding& window, X86VtableBinding secondaryType, std::string_view json);
    /** @brief Preserves native binding identity retained by snapshots. */
    X86ViewportBinding(const X86ViewportBinding&) = delete;
    /** @brief Prevents relocation while snapshots retain the originating binding. */
    X86ViewportBinding(X86ViewportBinding&&) = delete;
    /** @brief Captures a typed idle top-level viewport; caller excludes concurrent destruction and engine-field mutation throughout. */
    ViewportSnapshot Capture() const;
    /** @brief Requires the original object/window, valid idle state and unchanged dimensions/fullscreen; does not query or mutate Direct3D. */
    void RequireSameDisplay(const ViewportSnapshot& snapshot) const;
    /** @brief Requires originating binding and unchanged owner/window/type with a valid idle current viewport, while permitting a legitimate dimension/mode change. */
    void RequireIdentity(const ViewportSnapshot& snapshot) const;
private:
    /** @brief Retains only validated immutable role metadata and rejects missing, overlapping-role or writable fields. */
    X86ViewportBinding(const X86WindowObjectBinding& window, X86VtableBinding secondaryType,
        std::size_t secondaryOffset, std::uint32_t widthField, std::uint32_t heightField,
        std::uint32_t flagsField, std::uint32_t fullscreenMask, std::uint32_t childField, std::uint32_t busyField);
};
}
