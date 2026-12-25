#pragma once
#include "SessionConfigSnapshot.h"
#include "X86ConfigCacheAccess.h"
#include "X86CountedWideStringBinding.h"
#include "EngineConfigFileBinding.h"
#include "IniNumericBinding.h"
#include <HelenHook/SessionIniOverlay.h>

namespace helen::script {
/** @brief Composes authorized session-file staging and fixed cache reload/readback; the enclosing transaction owns mutation lockout and engine lifetime. */
class X86SessionConfig final {
private:
    /** @brief Required cache getters/reload and native logical filename share approved metadata. */
    const X86ConfigCacheAccess& Access;
    /** @brief Required typed engine user-root capture for physical path authorization. */
    const X86CountedWideStringBinding& UserRoot;
    /** @brief Required approved logical-name/relative-path relation. */
    const EngineConfigFileBinding& Mapping;
    /** @brief Required existing session publisher is the sole source of original path and write authority. */
    const helen::SessionIniOverlay& Overlay;
public:
    /** @brief Borrows approved dependencies without reading native state, files or starting a worker. */
    X86SessionConfig(const X86ConfigCacheAccess& access,const X86CountedWideStringBinding& userRoot,
        const EngineConfigFileBinding& mapping,const helen::SessionIniOverlay& overlay);
    /** @brief Authorizes current native filename/root and captures original/session bytes and cache identity without mutation. */
    SessionConfigSnapshot Capture() const;
    /** @brief Reads only the approved native cache key; performs no filesystem lookup and grants no staging authority. */
    std::wstring ReadNativeFilename() const;
    /** @brief Revalidates original bytes, filename mapping, route path and cache identity; does not require session bytes to remain pre-stage. */
    void Require(const SessionConfigSnapshot& snapshot) const;
    /** @brief Publishes approved edits against the captured session bytes, with original/location/cache checks before and after; failures belong to the outer sticky lock. */
    void Stage(const SessionConfigSnapshot& snapshot,std::span<const helen::IniValueEdit> edits) const;
    /** @brief Executes exactly one fixed reload for the captured logical filename under retained location/cache identity. */
    void Reload(const SessionConfigSnapshot& snapshot) const;
    /** @brief Validates selected expected integers before getters, then requires exact cache readback and preserved original/location/identity. */
    void VerifySelected(const SessionConfigSnapshot& snapshot,std::span<const IniNumericBinding> fields,
        std::span<const double> values,std::uint32_t selectedMask) const;
};
}
