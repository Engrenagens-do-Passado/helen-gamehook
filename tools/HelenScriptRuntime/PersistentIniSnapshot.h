#pragma once
#include "FileContentSnapshot.h"
#include <filesystem>
#include <optional>
#include <string>
#include <utility>

namespace helen::script {
class PersistentIniSetting;
/** @brief Owner-issued immutable saved-setting baseline; a missing key is explicit and never replaced by a fabricated value. */
class PersistentIniSnapshot final {
private:
    /** @brief Required issuer prevents another setting from adopting this baseline as its own authority. */
    const PersistentIniSetting& Owner;
    /** @brief Captured volume serial and file index reject same-content replacement before a later write transaction. */
    const std::uint32_t VolumeSerial;
    /** @brief Physical index captured together with Bytes; not a guarantee against mutation after preflight. */
    const std::uint64_t FileIndex;
public:
    /** @brief Selected declared candidate, not a worker-provided path. */
    const std::filesystem::path Path;
    /** @brief Exact original bytes used to detect changes beyond the selected key. */
    const std::string Bytes;
    /** @brief Existing text when the key is present; absence permits a later explicitly authorized upsert, not a default read. */
    const std::optional<std::string> Value;
private:
    friend class PersistentIniSetting;
    friend class PersistentIniWrite;
    /** @brief Can be issued only after native candidate inspection and bounded decoding. */
    PersistentIniSnapshot(const PersistentIniSetting& owner, std::filesystem::path path, FileContentSnapshot file, std::optional<std::string> value)
        : Owner(owner), VolumeSerial(file.VolumeSerial), FileIndex(file.FileIndex), Path(std::move(path)), Bytes(std::move(file.Bytes)), Value(std::move(value)) {}
};
}
