#include "X86ConfigCacheReload.h"
#include <windows.h>
#include <stdexcept>
#include <utility>

namespace helen::script {
X86ConfigCacheReload::X86ConfigCacheReload(MainImageCodeBinding findBinding, MainImageCodeBinding readBinding,
    X86MainImagePointerBinding cacheBinding, MainImageThreadBinding engineThread)
    : FindBinding(std::move(findBinding)), ReadBinding(std::move(readBinding)), CacheBinding(std::move(cacheBinding)),
      EngineThread(std::move(engineThread)), Owner(std::this_thread::get_id()) {
#if !defined(_M_IX86)
    throw std::runtime_error("Config reload ABI requires an x86 host");
#endif
}
void X86ConfigCacheReload::Reload(const std::wstring& filename) const {
    if (std::this_thread::get_id() != Owner) { throw std::logic_error("Config reload requires its owner thread"); }
    if (filename.empty() || filename.size() > 32767 || filename.find(L'\0') != std::wstring::npos) {
        throw std::invalid_argument("Config reload requires a bounded nonempty filename without embedded NULs");
    }
    const std::uintptr_t findEntry = FindBinding.Resolve();
    const std::uintptr_t readEntry = ReadBinding.Resolve();
    void* const cache = CacheBinding.Capture();
#if defined(_M_IX86)
    /** @brief Fixed x86 lookup ABI returns an existing file; the final argument forbids creation. */
    using Find = void*(__thiscall*)(void*, const wchar_t*, int);
    /** @brief Fixed x86 read ABI mutates the already-owned cached file and has no success return. */
    using Read = void(__thiscall*)(void*, const wchar_t*);
    EngineThread.Require();
    void* const file = reinterpret_cast<Find>(findEntry)(cache, filename.c_str(), 0);
    EngineThread.Require();
    CacheBinding.RequireSame(cache);
    if (file == nullptr) { throw std::runtime_error("Required cached config file is missing"); }
    MEMORY_BASIC_INFORMATION region;
    if (VirtualQuery(file, &region, sizeof(region)) != sizeof(region) || region.State != MEM_COMMIT ||
        (region.Protect != PAGE_READONLY && region.Protect != PAGE_READWRITE && region.Protect != PAGE_WRITECOPY)) {
        throw std::runtime_error("Cached config file receiver does not begin in readable data");
    }
    EngineThread.Require();
    reinterpret_cast<Read>(readEntry)(file, filename.c_str());
    EngineThread.Require();
    CacheBinding.RequireSame(cache);
#else
    (void)findEntry;
    (void)readEntry;
    (void)cache;
    throw std::runtime_error("Config reload ABI requires an x86 host");
#endif
}
}
