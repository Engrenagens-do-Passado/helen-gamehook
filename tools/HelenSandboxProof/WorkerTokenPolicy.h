#pragma once
#include <windows.h>
namespace helen::sandbox {
    /** @brief Verifies observed process authority, not just requested launch flags. */
    class WorkerTokenPolicy {
    private:
        /** @brief NT's SE_CHANGE_NOTIFY_PRIVILEGE value (phnt/ntseapi.h); the supervisor cross-checks its LUID using Windows before accepting workers. */
        static constexpr LUID TraversalPrivilege{23,0};
    public:
        /** @brief Refuses elevation before creating profiles, jobs or workers. */
        static void RequireUnelevatedHost();
        /** @brief Checks a borrowed query-only token; trusted supervisor code only, never a bridge capability. */
        static void RequireUnelevatedToken(HANDLE token);
        /** @brief Irreversibly removes unexpected privileges from an owned suspended worker before validation/resume. */
        static void RemoveUnexpectedPrivileges(HANDLE process);
        /** @brief Requires a capability-free LPAC token with exact identity and low integrity. */
        static void RequireRestricted(HANDLE process, PSID expectedAppContainerSid);
        /** @brief Refuses source/IPC execution outside the current process's fully validated LPAC token; does not replace supervisor identity checks. */
        static void RequireRestrictedSelf();
    private:
        /** @brief Applies the same complete token checks without an LSA privilege-name lookup unavailable inside LPAC. */
        static void RequireRestrictedWithKnownPrivileges(HANDLE process, PSID expectedAppContainerSid);
    };
}
