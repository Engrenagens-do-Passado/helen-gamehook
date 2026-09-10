#pragma once
#include <windows.h>
namespace helen::sandbox {
    /** @brief Verifies observed process authority, not just requested launch flags. */
    class WorkerTokenPolicy {
    public:
        /** @brief Refuses elevation before creating profiles, jobs or workers. */
        static void RequireUnelevatedHost();
        /** @brief Checks a borrowed query-only token; trusted supervisor code only, never a bridge capability. */
        static void RequireUnelevatedToken(HANDLE token);
        /** @brief Irreversibly removes unexpected privileges from an owned suspended worker before validation/resume. */
        static void RemoveUnexpectedPrivileges(HANDLE process);
        /** @brief Requires a capability-free LPAC token with exact identity and low integrity. */
        static void RequireRestricted(HANDLE process, PSID expectedAppContainerSid);
    };
}
