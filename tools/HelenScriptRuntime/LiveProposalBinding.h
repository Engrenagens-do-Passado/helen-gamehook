#pragma once
#include "LiveProposalTarget.h"

namespace helen::script {
/** @brief One native-approved event-to-target association, fixed before worker launch. */
struct LiveProposalBinding final {
    /** @brief Nonzero host event identity; never read from a worker result. */
    const std::uint32_t EventId;
    /** @brief Required target owned outside the router and retained until its supervisor is joined. */
    LiveProposalTarget& Target;
};
}
