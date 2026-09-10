#pragma once
#include <windows.h>
#include <winternl.h>
namespace helen::sandbox {
    /** @brief Native TOKEN_SECURITY_ATTRIBUTE_V1 ABI; not the differently shaped Win32 claim structure. */
    struct NativeTokenAttribute {
        /** @brief Counted UTF-16 attribute name in the returned native buffer. */
        UNICODE_STRING Name;
        /** @brief Native discriminant; this proof accepts only UINT64 (2). */
        USHORT ValueType;
        /** @brief Reserved ABI field, required to be zero. */
        USHORT Reserved;
        /** @brief Native attribute flags, required to be zero for this proof's LPAC marker. */
        ULONG Flags;
        /** @brief Number of typed values addressed by Values. */
        ULONG ValueCount;
        /** @brief Native union storage; dereferenced only after type and buffer bounds validation. */
        PVOID Values;
    };
}
