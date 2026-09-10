#pragma once
#include <windows.h>
#include <string>
namespace helen::sandbox::tests {
    /** @brief Native attack fixture shared by trusted positive controls and the restricted worker. */
    class NativeHostileProbe {
    public:
        /** @brief Returns zero only when the OS operation succeeds; returns its actual denial code otherwise. */
        static DWORD Run(const std::wstring& mode,const std::wstring& target);
    };
}
