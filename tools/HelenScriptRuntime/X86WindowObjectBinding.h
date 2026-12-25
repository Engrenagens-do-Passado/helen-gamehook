#pragma once
#include "X86SingleObjectBinding.h"
#include "X86VtableBinding.h"
#include "WindowObjectSnapshot.h"

namespace helen::script {
/** @brief Composes native single-object/type/window checks without choosing game layouts or exposing pointers to scripts. */
class X86WindowObjectBinding final {
private:
    /** @brief Exactly one native object is required under initialized engine-thread authority. */
    const X86SingleObjectBinding Owner;
    /** @brief Independently approved primary object type and selected method identities. */
    const X86VtableBinding Type;
    /** @brief Native-declared payload field containing the x86 HWND bit pattern. */
    const std::uint32_t WindowField;
public:
    /** @brief Complete approved object extent and named integer field layout. */
    const Int32PayloadLayout Layout;
    /** @brief Retains native declarations without reading engine state; caller retains executable/layout approval. */
    X86WindowObjectBinding(X86SingleObjectBinding owner, X86VtableBinding type, Int32PayloadLayout layout, std::uint32_t windowField);
    /** @brief Keeps snapshot binding identity stable for its complete lifetime. */
    X86WindowObjectBinding(const X86WindowObjectBinding&) = delete;
    /** @brief Prevents relocation while native snapshots retain this binding. */
    X86WindowObjectBinding(X86WindowObjectBinding&&) = delete;
    /** @brief Copies the typed object, validates its window and rechecks owner/window identity without waits or mutations. */
    WindowObjectSnapshot Capture() const;
    /** @brief Rechecks original binding/object/window identities while allowing legitimate changes in other native fields. */
    void RequireIdentity(const WindowObjectSnapshot& snapshot) const;
    /** @brief Requires the approved subobject type in both baseline and fresh owned bytes at a bounded DWORD-aligned offset; never invokes a method. Caller excludes object destruction throughout the operation. */
    void RequireSubobject(const WindowObjectSnapshot& snapshot, const X86VtableBinding& type, std::size_t offset) const;
};
}
