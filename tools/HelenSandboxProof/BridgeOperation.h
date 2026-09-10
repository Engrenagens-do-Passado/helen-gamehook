#pragma once
#include <cstdint>
namespace helen::sandbox {
    /** @brief Closed wire operation set; the proof cannot express arbitrary native work. */
    enum class BridgeOperation : std::uint16_t {
        /** @brief Reads the host-owned demonstration snapshot; its request value must be zero. */
        ReadSnapshot = 1,
        /** @brief Returns the fixed demonstration snapshot. Never accepted as a command. */
        Snapshot = 2
    };
}
