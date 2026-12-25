#pragma once
#include "X86SessionConfig.h"
#include "X86PayloadApplication.h"
#include "X86OwnerInt32Binding.h"
#include "X86RenderingFlush.h"
#include "ConfigPayloadField.h"
#include "LiveIniGrant.h"

namespace helen::script {
/** @brief Native settings phase composes session reload, cache guards, conditional scalar update, no-save Apply, flush and readback; never performs a display operation or publishes success. */
class X86SessionPayloadApply final {
private:
    /** @brief Required identity-bound session staging/reload owner. */
    const X86SessionConfig& Session;
    /** @brief Required reader must issue the cache identity in the session snapshot. */
    const X86ConfigCacheReader& Cache;
    /** @brief Required complete payload source and writable field projection. */
    const MainImagePayloadBinding& Payload;
    /** @brief Required no-save caller with settings-control and renderer-mirror checks. */
    const X86PayloadApplication& Application;
    /** @brief Required separate conditional owner-scalar writer. */
    const X86OwnerInt32Binding& Scalar;
    /** @brief Required synchronous engine rendering barrier. */
    const X86RenderingFlush& Rendering;
    /** @brief Required approved ordered native fields and mutation mask. */
    const LiveIniGrant& Grant;
    /** @brief Native-approved numeric index supplying the owner-scalar target. */
    const std::uint32_t ScalarField;
    /** @brief Native-approved subset of fields projected into the complete copied payload. */
    const std::uint32_t PayloadMask;
    /** @brief Required cache/payload equalities before any cache reload or engine mutation. */
    const std::vector<ConfigPayloadField> BeforeGuards;
    /** @brief Required reloaded cache/incoming-payload equalities that suppress unintended stock mutations. */
    const std::vector<ConfigPayloadField> ReloadGuards;
public:
    /** @brief Validates immutable field roles and retains required bindings without native reads or calls. */
    X86SessionPayloadApply(const X86SessionConfig& session,const X86ConfigCacheReader& cache,const MainImagePayloadBinding& payload,
        const X86PayloadApplication& application,const X86OwnerInt32Binding& scalar,const X86RenderingFlush& rendering,
        const LiveIniGrant& grant,std::uint32_t scalarField,std::uint32_t payloadMask,
        std::vector<ConfigPayloadField> beforeGuards,std::vector<ConfigPayloadField> reloadGuards);
    /** @brief Requires exact complete selected-copy construction, native domains, scalar readiness, settings control and pre-reload cache guards before staging. */
    void RequireReady(const SessionConfigSnapshot& session,std::span<const std::byte> baseline,std::span<const std::byte> incoming,
        const OwnerInt32Snapshot& scalar,std::span<const double> values,std::uint32_t selectedMask) const;
    /** @brief Rechecks readiness, reloads once, verifies guards, conditionally updates scalar, applies once with save=false, flushes and verifies; caller owns the sticky mutation boundary. */
    void Apply(const SessionConfigSnapshot& session,std::span<const std::byte> baseline,std::span<const std::byte> incoming,
        const OwnerInt32Snapshot& scalar,std::span<const double> values,std::uint32_t selectedMask) const;
    /** @brief Rechecks complete payload, selected mirrors/cache, scalar ownership/value and original/session identity after later display operations. */
    void Verify(const SessionConfigSnapshot& session,std::span<const std::byte> incoming,const OwnerInt32Snapshot& scalar,
        std::span<const double> values,std::uint32_t selectedMask) const;
private:
    /** @brief Validates payload identities and rejects duplicate guard fields or cache keys during construction, before any mutation is possible. */
    void RequireGuards(std::span<const ConfigPayloadField> guards) const;
};
}
