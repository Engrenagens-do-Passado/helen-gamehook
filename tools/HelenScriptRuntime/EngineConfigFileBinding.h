#pragma once
#include <filesystem>
#include <string>
#include <string_view>

namespace helen::script {
/** @brief Pack-declared relation between an exact engine cache key and the native-protected original file; no write authority. */
class EngineConfigFileBinding final {
private:
    /** @brief Exact bounded logical key, compared only and never resolved as a filesystem path. */
    const std::wstring LogicalName;
    /** @brief Validated normalized relative file path below the independently captured engine user root. */
    const std::filesystem::path RelativePath;
public:
    /** @brief Requires the exact approved cache key without filesystem inspection; this alone grants no file mutation authority. */
    void RequireLogicalName(std::wstring_view logicalName) const;
    /** @brief Parses exactly two required bounded fields and refuses traversal/device/absolute physical paths. */
    static EngineConfigFileBinding Parse(std::string_view json);
    /** @brief Requires the captured key and translated existing regular file to match the native-approved original. */
    void Require(const std::wstring& logicalName, const std::filesystem::path& userRoot, const std::filesystem::path& original) const;
private:
    /** @brief Retains validated mappings without accessing files or accepting worker-selected paths. */
    EngineConfigFileBinding(std::wstring logicalName, std::filesystem::path relativePath);
};
}
