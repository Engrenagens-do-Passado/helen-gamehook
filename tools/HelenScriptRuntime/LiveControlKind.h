#pragma once
#include <cstdint>

namespace helen::script {
/** @brief Closed set of lifecycle messages, separate from numeric events and never interpreted as native capabilities. */
enum class LiveControlKind : std::uint8_t {
    /** @brief Host begins source transfer at sequence zero with a bounded byte length. */
    Source = 1,
    /** @brief Worker confirms successful one-time source initialization. */
    Ready = 2,
    /** @brief Host requests shutdown after the named last completed event. */
    Close = 3,
    /** @brief Worker acknowledges orderly shutdown; host must still verify its zero process exit. */
    Closed = 4,
    /** @brief Worker reports terminal failure followed by a bounded diagnostic payload. */
    Failed = 5
};
}
