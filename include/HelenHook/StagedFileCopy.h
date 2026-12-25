#pragma once
#include <filesystem>

namespace helen {
/** @brief Owns a unique private sibling copy until a caller publishes it or explicitly checks cleanup. */
class StagedFileCopy final {
private:
    /** @brief Only this generated sibling is ever removed; the source is never a cleanup target. */
    std::filesystem::path Path;
    /** @brief True after checked cleanup confirms removal or prior consumption by publication. */
    bool Closed = false;
    /** @brief Set only when a failed persistent transaction transfers cleanup responsibility to explicit recovery. */
    bool RetainedForRecovery = false;
public:
    /** @brief Creates and copies a sibling of an existing trusted source, failing without returning partial ownership. */
    explicit StagedFileCopy(const std::filesystem::path& source);
    /** @brief Cleans during exception unwinding and logs secondary cleanup errors without replacing the original failure. */
    ~StagedFileCopy() noexcept;
    /** @brief Prevents duplicated cleanup ownership. */
    StagedFileCopy(const StagedFileCopy&) = delete;
    /** @brief Prevents replacing an active owned staging path. */
    StagedFileCopy& operator=(const StagedFileCopy&) = delete;
    /** @brief Borrows the owned sibling path; authority remains with its native lifetime owner. */
    const std::filesystem::path& GetPath() const noexcept;
    /** @brief Checks removal or prior publication consumption, throwing if an owned artifact cannot be cleaned. */
    void Close();
    /** @brief Leaves the owned baseline on disk during destruction after uncertain mutation; caller must retain its exact recovery path. */
    void PreserveForRecovery() noexcept;
private:
    /** @brief Copies trusted staging bytes through the kernel export, avoiding recursive entry into this module's hooked imports. */
    static bool CopyNative(const std::filesystem::path& source, const std::filesystem::path& destination);
    /** @brief Removes only the owned staging path through the kernel export, safe while routing serialization is retained. */
    static bool RemoveNative(const std::filesystem::path& path) noexcept;
};
}
