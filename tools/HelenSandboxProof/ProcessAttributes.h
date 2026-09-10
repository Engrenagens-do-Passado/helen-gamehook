#pragma once
#include <windows.h>
#include <vector>
namespace helen::sandbox {
    /** @brief Owns initialized process-attribute storage until CreateProcess has consumed it. */
    class ProcessAttributes {
    private:
        /** @brief Buffer sized by the Windows API and never resized after initialization. */
        std::vector<unsigned char> Storage;
        /** @brief Owns attribute value bytes until the native list is deleted; nested pointers remain borrowed. */
        std::vector<std::vector<unsigned char>> Values;
    public:
        /** @brief Allocates the exact number of attributes required by the restricted launch. */
        explicit ProcessAttributes(DWORD count);
        /** @brief Deletes API-managed attribute contents before freeing backing storage. */
        ~ProcessAttributes();
        /** @brief Prevents copying initialized API pointers. */
        ProcessAttributes(const ProcessAttributes&) = delete;
        /** @brief Returns the borrowed initialized attribute list. */
        LPPROC_THREAD_ATTRIBUTE_LIST Get() noexcept;
        /** @brief Copies a required attribute value and retains its bytes until native list destruction. */
        void Set(DWORD_PTR key,void* value,SIZE_T size);
    };
}
