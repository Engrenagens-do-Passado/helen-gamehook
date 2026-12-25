#pragma once
#include "FileContentSnapshot.h"
#include <filesystem>
#include <string>
namespace helen::script {
/** @brief Snapshots bounded native-approved assets while pinning every ordinary ancestor and the single-link file against replacement. */
class ScriptAssetReader final {
public:
    /** @brief Reads one nonempty ordinary local file up to the supplied 1..65536 byte budget, refusing concurrent write/delete sharing. */
    static std::string Read(const std::filesystem::path& path, unsigned long maximum);
    /** @brief Reads native-approved configuration bytes up to 16 MiB, including an empty file; script/profile budgets remain unchanged. */
    static std::string ReadConfiguration(const std::filesystem::path& path);
    /** @brief Captures configuration bytes and volume/file identity from the same pinned handle, without granting any write authority. */
    static FileContentSnapshot ReadConfigurationSnapshot(const std::filesystem::path& path);
private:
    /** @brief Shares pinned ordinary-file capture while callers explicitly select their own byte and empty-file policy. */
    static FileContentSnapshot ReadBounded(const std::filesystem::path& path, unsigned long maximum, bool allowEmpty);
};
}
