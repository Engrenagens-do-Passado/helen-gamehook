#pragma once
#include "ConfigCacheIdentity.h"
#include <HelenHook/SessionIniSnapshot.h>
#include <filesystem>

namespace helen::script {
class X86SessionConfig;
/** @brief Native preflight observation binds one authorized logical filename, session publisher and cache identity. */
class SessionConfigSnapshot final {
    friend class X86SessionConfig;
private:
    /** @brief Required issuing composition must outlive every use of this snapshot. */
    const X86SessionConfig& Binding;
    /** @brief Exact selected session route path; route replacement is not silently accepted. */
    const std::filesystem::path OverlayPath;
public:
    /** @brief Authorized engine logical filename, never a worker-selected physical path. */
    const std::wstring Filename;
    /** @brief Complete original/session byte baseline owned by the existing overlay publisher. */
    const helen::SessionIniSnapshot Ini;
    /** @brief Borrowed original cache identity retained across stage, reload and readback. */
    const ConfigCacheIdentity Cache;
private:
    /** @brief Only validated native capture may issue this immutable session observation. */
    SessionConfigSnapshot(const X86SessionConfig& binding,std::filesystem::path overlay,std::wstring filename,
        helen::SessionIniSnapshot ini,ConfigCacheIdentity cache)
        : Binding(binding),OverlayPath(std::move(overlay)),Filename(std::move(filename)),Ini(std::move(ini)),Cache(cache) {}
};
}
