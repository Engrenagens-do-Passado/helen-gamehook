#pragma once
#include "LiveProposalTarget.h"

namespace helen::script {
/** @brief Captured native identity and selected target remain inseparable for one serialized operation. */
struct LiveProposalInvocation final {
    /** @brief Immutable native request identity used to reject target substitution and mismatched completions. */
    const NativeEventPacket Request;
    /** @brief The exact target whose Begin succeeded; no later result can select another. */
    LiveProposalTarget& Target;
};
}
