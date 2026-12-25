#pragma once
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace helen {
/** @brief Pack-owned persistent key declaration; it describes candidates but grants no runtime write authority by itself. */
class PersistentIniSettingDefinition final {
public:
    /** @brief Identifier resolved within the requesting pack by a separate installed approval. */
    std::string Id;
    /** @brief Explicit game or Documents root, resolved natively rather than supplied by script output. */
    std::string Root;
    /** @brief Ordered bounded relative candidate files; selection must remain native and baseline-verified. */
    std::vector<std::filesystem::path> Paths;
    /** @brief Exact declared section; persistent authority never expands to other sections in the same file. */
    std::string Section;
    /** @brief Exact declared key; session routing ownership remains a separate concern. */
    std::string Key;
    /** @brief Retains all required validated manifest fields; no synthetic path, section or setting default is created. */
    PersistentIniSettingDefinition(std::string id, std::string root, std::vector<std::filesystem::path> paths,
        std::string section, std::string key)
        : Id(std::move(id)), Root(std::move(root)), Paths(std::move(paths)), Section(std::move(section)), Key(std::move(key)) {}
};
}
