#pragma once
#include "PersistentIniSnapshot.h"
#include <vector>

namespace helen::script {
/** @brief Native candidate selector and snapshot validator; this owner neither grants script authority nor writes files. */
class PersistentIniSetting final {
private:
    friend class PersistentIniWrite;
    /** @brief Ordered approved absolute candidates: first existing key wins, otherwise the last existing file is the upsert candidate. */
    const std::vector<std::filesystem::path> Paths;
    /** @brief Required declared ASCII section, independent of filesystem path normalization. */
    const std::string Section;
    /** @brief Required declared ASCII key whose presence/value is decoded from original bytes. */
    const std::string Key;
public:
    /** @brief Validates 1..8 distinct normalized local candidates and key syntax without reading files or creating defaults. */
    PersistentIniSetting(std::vector<std::filesystem::path> paths, std::string section, std::string key);
    /** @brief Snapshot issuer identity is stable for its entire lifetime and cannot be copied. */
    PersistentIniSetting(const PersistentIniSetting&) = delete;
    /** @brief Prevents replacing resource identity while captured operations refer to it. */
    PersistentIniSetting& operator=(const PersistentIniSetting&) = delete;
    /** @brief Captures pinned original bytes and native selection; missing files are candidates, unreadable/malformed files are failures. */
    PersistentIniSnapshot Capture() const;
    /** @brief Rejects a foreign owner, changed selection, physical replacement or changed selected bytes; preflight does not replace a retained write transaction. */
    void RequireCurrent(const PersistentIniSnapshot& snapshot) const;
};
}
