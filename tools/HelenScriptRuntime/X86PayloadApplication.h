#pragma once
#include "X86NoSavePayloadApply.h"
#include "MainImagePayloadBinding.h"

namespace helen::script {
/** @brief Composes native no-save payload application with settings-control, stale-baseline and selected renderer-mirror checks; never publishes success itself. */
class X86PayloadApplication final {
private:
    /** @brief Required fixed-ABI caller outlives this composition. */
    const X86NoSavePayloadApply& NativeApply;
    /** @brief Required complete settings payload source, excluding unrelated receiver metadata. */
    const MainImagePayloadBinding& Payload;
    /** @brief Required native control source; the selected field must be zero while game-owned. */
    const MainImagePayloadBinding& Control;
    /** @brief Explicit read-only control-field identity, not a hardcoded engine offset. */
    const std::uint32_t ControlField;
    /** @brief Required independent renderer mirror source. */
    const MainImagePayloadBinding& Mirrors;
    /** @brief Explicit native mask of fields that have renderer mirrors; not worker-selected authority. */
    const std::uint64_t MirrorMask;
public:
    /** @brief Validates immutable field roles without reading native state; all borrowed bindings must outlive this object. */
    X86PayloadApplication(const X86NoSavePayloadApply& nativeApply, const MainImagePayloadBinding& payload,
        const MainImagePayloadBinding& control, std::uint32_t controlField, const MainImagePayloadBinding& mirrors, std::uint64_t mirrorMask);
    /** @brief Requires game control, an unchanged complete baseline and native-call eligibility without mutation. */
    void RequireReady(std::span<const std::byte> baseline, std::span<const std::byte> incoming) const;
    /** @brief Rechecks readiness and invokes the fixed no-save ABI exactly once; outer transaction owns staging, flush and sticky failure handling. */
    void Apply(std::span<const std::byte> baseline, std::span<const std::byte> incoming) const;
    /** @brief After the caller's required rendering flush, requires exact full payload and every selected declared mirror, with control retained; no retry or publication. */
    void Verify(std::span<const std::byte> incoming, std::span<const double> values, std::uint64_t selectedMask) const;
private:
    /** @brief Requires the approved settings-control field to remain zero on the native engine thread. */
    void RequireControl() const;
    /** @brief Requires exact-size expected bytes and a complete equal fresh native payload. */
    void RequirePayload(std::span<const std::byte> expected) const;
};
}
