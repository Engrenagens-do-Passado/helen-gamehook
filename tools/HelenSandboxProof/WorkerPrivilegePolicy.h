#pragma once
#include <windows.h>
#include <span>
#include <stdexcept>
#include <string>
namespace helen::sandbox {
    /** @brief Requires retained token privileges to match the minimal worker allowlist, even when disabled. */
    class WorkerPrivilegePolicy {
    public:
        /** @brief Validates borrowed privilege records against the explicitly resolved traverse privilege. */
        static void Require(std::span<const LUID_AND_ATTRIBUTES> privileges, const LUID& traverse) {
            for (const LUID_AND_ATTRIBUTES& privilege : privileges) {
                if (privilege.Luid.LowPart!=traverse.LowPart || privilege.Luid.HighPart!=traverse.HighPart) {
                    throw std::invalid_argument("Worker retains an unexpected privilege: LUID="+std::to_string(privilege.Luid.LowPart)+", attributes="+std::to_string(privilege.Attributes));
                }
            }
        }
    };
}
