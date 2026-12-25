#pragma once
#include <windows.h>
#include <string>
namespace helen::sandbox::tests {
    /** @brief Native attack fixture shared by trusted positive controls and the restricted worker. */
    class NativeHostileProbe {
        /** @brief Opens only the machine Winsock catalog for read access and returns the registry status without modifying values or ACLs. */
        static DWORD ReadWinsockCatalog();
    public:
        /** @brief Decodes only the prepared-launcher fixture's live-shaped network descriptor; the hostile worker deliberately does not implement live IPC. */
        static DWORD RunPreparedNetwork(const std::wstring& descriptor);
        /** @brief Returns zero only when the OS operation succeeds; returns its actual denial code otherwise. */
        static DWORD Run(const std::wstring& mode,const std::wstring& target);
    };
}
