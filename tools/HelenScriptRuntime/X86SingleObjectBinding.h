#pragma once
#include "X86MainImagePointerBinding.h"
#include "MainImagePayloadBinding.h"

namespace helen::script {
/** @brief Native-only single-element object-array resolver; count and pointer identity checks do not replace caller-owned lifetime exclusion. */
class X86SingleObjectBinding final {
private:
    /** @brief Main-image slot containing the array storage pointer. */
    const X86MainImagePointerBinding Data;
    /** @brief Main-image signed count captured under initialized engine-thread authority. */
    const MainImagePayloadBinding Count;
public:
    /** @brief Parses two distinct aligned native slot RVAs without reading engine state; rejects non-x86 pointer ABI. */
    static X86SingleObjectBinding Parse(std::string_view json, MainImageThreadBinding engineThread);
    /** @brief Requires exactly one element, stable data/count and a nonnull ordinary-data object; exposes pointer only to trusted native code. */
    void* Capture() const;
    /** @brief Requires the original native object under the same single-element invariant; never replaces the caller's baseline. */
    void RequireSame(void* expected) const;
private:
    /** @brief Composes validated native slot and four-byte count bindings without resolution or mutation. */
    X86SingleObjectBinding(std::uint32_t dataRva, std::uint32_t countRva, MainImageThreadBinding engineThread);
    /** @brief Reads exactly one complete ordinary-data x86 pointer and rejects missing or unreadable final storage. */
    static void* ReadElement(void* data);
    /** @brief Captures the required signed cardinality, rejecting zero, negative or multiple objects. */
    void RequireSingle() const;
};
}
