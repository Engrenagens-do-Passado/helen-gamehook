#pragma once
#include <windows.h>
#include <string>
namespace helen::sandbox {
    /** @brief Durable ownership records let the external runner recover only this fixture's resources. */
    class FixtureJournal {
        /** @brief Appends one bounded ASCII record to the supervisor output directory and flushes it before returning. */
        static void Append(const std::string& record);
    public:
        /** @brief Records a new random profile name before the OS profile creation can occur. */
        static void Profile(const std::wstring& name);
        /** @brief Records PID and creation time before a newly created worker can be resumed. */
        static void Worker(HANDLE process,DWORD id);
    };
}
