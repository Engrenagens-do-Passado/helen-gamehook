#pragma once
#include <windows.h>
#include <string>
namespace helen::sandbox {
    /** @brief Owns only a newly created per-run container identity; never adopts an existing profile. */
    class AppContainerProfile {
    private:
        /** @brief Unique name whose profile may be deleted by this owner. */
        std::wstring Name;
        /** @brief SID allocated by the profile API and released using FreeSid. */
        PSID Sid;
        /** @brief Tracks successful profile deletion independently of SID ownership. */
        bool Deleted;
    public:
        /** @brief Creates a capability-free profile after checking host elevation. */
        AppContainerProfile();
        /** @brief Prevents duplicated profile ownership. */
        AppContainerProfile(const AppContainerProfile&) = delete;
        /** @brief Deletes only this run's profile and reports cleanup failures to stderr. */
        ~AppContainerProfile();
        /** @brief Returns the live profile SID as a borrowed pointer. */
        PSID GetSid() const noexcept;
        /** @brief Deletes the profile with observable failure; call after every worker has exited. */
        void Close();
    };
}
