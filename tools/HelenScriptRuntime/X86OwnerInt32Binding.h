#pragma once
#include "MainImageCodeBinding.h"
#include "MainImageThreadBinding.h"
#include "X86MainImagePointerBinding.h"
#include "OwnerInt32Snapshot.h"
#include <windows.h>

namespace helen::script {
/** @brief Native-only bounded owner-field capture/compare-exchange; caller must exclude owner destruction and admit executable/layout authority. */
class X86OwnerInt32Binding final {
private:
    /** @brief Required initialized engine-thread authority around observations and writes. */
    const MainImageThreadBinding EngineThread;
    /** @brief Approved main-image object pointer slot, not a worker-selected address. */
    const X86MainImagePointerBinding Owner;
    /** @brief Exact compiled code evidence for the approved layout; checked but never invoked. */
    const MainImageCodeBinding Evidence;
    /** @brief Aligned offset into the live object, bounded to 64 KiB. */
    const std::uint32_t Offset;
    /** @brief Inclusive declared field domain. */
    const std::int32_t Minimum;
    /** @brief Inclusive upper field domain. */
    const std::int32_t Maximum;
public:
    /** @brief Parses exactly five roles from at most 8192 bytes without resolving engine state; non-x86 hosts refuse. */
    static X86OwnerInt32Binding Parse(std::string_view json, MainImageThreadBinding engineThread);
    /** @brief Prevents snapshot identity being invalidated by copying a binding. */
    X86OwnerInt32Binding(const X86OwnerInt32Binding&) = delete;
    /** @brief Prevents moving a binding while any snapshots refer to it. */
    X86OwnerInt32Binding(X86OwnerInt32Binding&&) = delete;
    /** @brief Captures a required in-domain value under stable owner/thread identity; does not grant script pointer access. */
    OwnerInt32Snapshot Capture() const;
    /** @brief Refuses invalid, stale or nonwritable updates before transaction staging without modifying the native field. */
    void RequireReady(const OwnerInt32Snapshot& expected, double selected) const;
    /** @brief Performs one exact compare/exchange against this binding's snapshot; stale state or post-write identity loss throws without retry. */
    void Apply(const OwnerInt32Snapshot& expected, double selected) const;
    /** @brief Requires the selected value on the exact originally captured owner and binding; replacement owners never satisfy readback. */
    void Verify(const OwnerInt32Snapshot& expected, double selected) const;
private:
    /** @brief Retains validated native declarations without reading or mutating engine storage. */
    X86OwnerInt32Binding(const JsonValue& root, MainImageThreadBinding engineThread);
    /** @brief Resolves a complete aligned ordinary data field and optionally requires private writable storage. */
    volatile LONG* RequireField(void* object, bool writable) const;
    /** @brief Rejects nonfinite/fractional or out-of-domain values before narrowing. */
    std::int32_t RequireValue(double value) const;
};
}
