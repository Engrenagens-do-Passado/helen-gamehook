#pragma once
#include <filesystem>
#include <string>

namespace helen::script {
/** @brief One resolved persistent key claim used only during all-pack activation admission. */
struct PersistentKeyClaim final {
    /** @brief Absolute ordinary long path; aliases are rejected before collecting the claim. */
    std::filesystem::path Path;
    /** @brief Exact declared section, compared case-insensitively without filesystem normalization. */
    std::string Section;
    /** @brief Exact declared key, kept separate from the section to avoid delimiter ambiguity. */
    std::string Key;
};
}
