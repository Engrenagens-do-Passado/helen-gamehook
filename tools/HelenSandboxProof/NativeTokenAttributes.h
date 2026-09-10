#pragma once
#include "NativeTokenAttribute.h"
namespace helen::sandbox {
    /** @brief Native TOKEN_SECURITY_ATTRIBUTES_INFORMATION version-one ABI header. */
    struct NativeTokenAttributes {
        /** @brief Structure version; only version one is accepted. */
        USHORT Version;
        /** @brief Reserved ABI field, required to be zero. */
        USHORT Reserved;
        /** @brief Number of attribute records in the buffer. */
        ULONG AttributeCount;
        /** @brief Borrowed record array, validated against the returned allocation before reading. */
        NativeTokenAttribute* Attributes;
    };
}
