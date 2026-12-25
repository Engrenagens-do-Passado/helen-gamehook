#pragma once
#include "PersistentIniSetting.h"
#include <HelenHook/FileWriteRoutingService.h>
#include <memory>

namespace helen::script {
class PersistentIniWrite;
/** @brief Serialized native persistence owner; callers supply approved values, never paths, and retain this owner longer than its transaction. */
class PersistentIniWriter final {
private:
    friend class PersistentIniWrite;
    /** @brief Required native selector owns exact candidate/key authority. */
    PersistentIniSetting& Setting;
    /** @brief Required routing service serializes saves, including when the selected original has no session route. */
    FileWriteRoutingService& Routing;
    /** @brief One transaction may await dependent publication; this owner is confined to its host operation thread. */
    bool Busy = false;
    /** @brief Sticky refusal after any attempted original mutation whose complete operation was not verified. */
    bool Locked = false;
    /** @brief Verified pre-write sibling remains available until completion or explicit external recovery. */
    std::optional<std::filesystem::path> Recovery;
public:
    /** @brief Binds required native owners without reading or writing files. */
    PersistentIniWriter(PersistentIniSetting& setting, FileWriteRoutingService& routing);
    /** @brief Prevents copying pending state or recovery ownership. */
    PersistentIniWriter(const PersistentIniWriter&) = delete;
    /** @brief Prevents replacing dependencies while an operation is outstanding. */
    PersistentIniWriter& operator=(const PersistentIniWriter&) = delete;
    /** @brief Persists one approved key and synchronizes only that key; returned transaction must be completed after dependent native publication. */
    std::unique_ptr<PersistentIniWrite> Begin(const PersistentIniSnapshot& snapshot, const std::string& value);
    /** @brief Reports sticky uncertainty; no retry/unlock fallback is exposed. */
    bool IsLocked() const noexcept;
    /** @brief Borrows the native recovery location; it must not be exposed as worker filesystem authority. */
    const std::optional<std::filesystem::path>& RecoveryPath() const noexcept;
};
}
