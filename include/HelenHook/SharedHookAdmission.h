#pragma once
#include <HelenHook/PackScopedHookDefinition.h>

namespace helen {
/** @brief Merges explicitly shared native recipes only after complete metadata and immutable asset-byte agreement. */
class SharedHookAdmission final {
public:
    /** @brief Appends a unique recipe or verifies a shared duplicate; failure preserves the existing recipe list and reports the conflict. */
    static bool TryAppend(std::vector<PackScopedHookDefinition>& hooks, PackScopedHookDefinition candidate, std::string& failure);
private:
    /** @brief Captures 1..1048576 bytes from the resolved ordinary asset while denying concurrent writers and deletion. */
    static std::shared_ptr<const std::vector<std::uint8_t>> ReadSnapshot(const PackScopedHookDefinition& hook);
    /** @brief Compares every operational field and relocation plus complete snapshot bytes; asset path spelling is not identity. */
    static bool Equivalent(const PackScopedHookDefinition& left, const PackScopedHookDefinition& right);
};
}
