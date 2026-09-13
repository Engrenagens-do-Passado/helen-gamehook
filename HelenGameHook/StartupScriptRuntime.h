#pragma once
#include <filesystem>
#include <string>

namespace helen {
class ActivePackSet;
class RuntimeLayout;
class RuntimeValueStore;
class CommandDispatcher;
/** @brief Evaluates host-approved scalar scripts only during unpublished process-entry initialization. */
class StartupScriptRuntime final {
public:
    /** @brief Captures registered inputs, verifies pack/profile ownership, evaluates restricted workers and commits slots before hooks exist. */
    static void Initialize(const RuntimeLayout& layout, const ActivePackSet& packs,
        const CommandDispatcher& commands, RuntimeValueStore& values);
private:
    /** @brief Reads one bounded ordinary local file while pinning every ancestor against rename/reparse replacement. */
    static std::string ReadBounded(const std::filesystem::path& path, unsigned long maximum);
};
}
