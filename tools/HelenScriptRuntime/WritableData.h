#pragma once
#include <windows.h>

namespace helen::script {
/** @brief Accepts ordinary writable data. Proton also reports private PE data as copy-on-write after initialization. */
inline bool IsWritableData(const MEMORY_BASIC_INFORMATION& region) {
#ifdef HELEN_PROTON_WORKER
    if (region.Protect == PAGE_WRITECOPY && region.Type == MEM_IMAGE &&
        region.AllocationBase == GetModuleHandleW(nullptr)) {
        return true;
    }
#endif
    return region.Protect == PAGE_READWRITE;
}
}
