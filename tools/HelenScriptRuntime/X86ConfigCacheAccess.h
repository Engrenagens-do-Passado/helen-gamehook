#pragma once
#include "X86ConfigCacheReader.h"
#include "X86ConfigCacheReload.h"
#include "MainImageWideStringBinding.h"
#include <filesystem>
#include <string_view>

namespace helen::script {
class X86CountedWideStringBinding;
class EngineConfigFileBinding;
/** @brief Native-only composition of one approved cache's fixed getter/reload bindings; never a worker-selected call interface. */
class X86ConfigCacheAccess final {
public:
    /** @brief Engine-owned inline filename source; capture and authorize it during transaction preflight. */
    const MainImageWideStringBinding Filename;
    /** @brief Immutable reader for the declared cache, retaining owner-thread checks on every call. */
    const X86ConfigCacheReader Reader;
    /** @brief Immutable reload operation for that same cache; enclosing transaction owns mutation verification. */
    const X86ConfigCacheReload Reloader;
    /** @brief Parses exactly seven required native binding roles from at most 16 KiB without resolving or invoking them. */
    static X86ConfigCacheAccess Parse(std::string_view json);
    /** @brief Captures native filename/root, validates their protected-file mapping and rejects changed strings before returning the logical filename. */
    std::wstring RequireFile(const X86CountedWideStringBinding& userRoot, const EngineConfigFileBinding& mapping,
        const std::filesystem::path& original) const;
private:
    /** @brief Constructs both adapters from the same validated cache slot; no native getter/reload executes. */
    explicit X86ConfigCacheAccess(const JsonValue& root);
};
}
