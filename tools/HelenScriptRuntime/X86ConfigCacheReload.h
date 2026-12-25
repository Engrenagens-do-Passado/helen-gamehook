#pragma once
#include "MainImageCodeBinding.h"
#include "X86MainImagePointerBinding.h"
#include "MainImageThreadBinding.h"
#include <string>
#include <thread>

namespace helen::script {
/** @brief Native-only fixed-ABI reload of an existing cached file; successful return does not establish setting readback. */
class X86ConfigCacheReload final {
private:
    /** @brief Approved find-existing-file entry, always invoked with creation disabled. */
    const MainImageCodeBinding FindBinding;
    /** @brief Approved read-file entry invoked only after finding a required receiver. */
    const MainImageCodeBinding ReadBinding;
    /** @brief Engine-owned cache slot, whose identity must remain stable across the calls. */
    const X86MainImagePointerBinding CacheBinding;
    /** @brief Required initialized engine-thread authority, checked around both lookup and reload calls. */
    const MainImageThreadBinding EngineThread;
    /** @brief Only the constructing native owner thread may invoke reload. */
    const std::thread::id Owner;
public:
    /** @brief Retains approved descriptors without invoking engine code; x86 ABI only. */
    X86ConfigCacheReload(MainImageCodeBinding findBinding, MainImageCodeBinding readBinding,
        X86MainImagePointerBinding cacheBinding, MainImageThreadBinding engineThread);
    /** @brief Reloads an existing file; caller must establish filename authority, receiver lifetime, staging and mutation lockout. */
    void Reload(const std::wstring& filename) const;
};
}
