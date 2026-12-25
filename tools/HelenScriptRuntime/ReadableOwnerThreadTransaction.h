#pragma once
#include "OwnerThreadTransaction.h"

namespace helen::script {
/** @brief Explicit optional recipe capability for bounded native snapshots; ordinary mutation-only recipes cannot impersonate readers. */
class ReadableOwnerThreadTransaction : public OwnerThreadTransaction {
public:
    /** @brief Returns the immutable approved field count without reading game state, for preactivation menu admission. */
    virtual std::size_t StateValueCount() const noexcept = 0;
    /** @brief Captures fresh finite native values on the owner thread; unavailable or unsafe state must throw, never return defaults. */
    virtual std::vector<double> ReadState() const = 0;
    /** @brief Captures only a selected approved field and its necessary sources; unrelated unavailable fields must not force defaults or failure. */
    virtual double ReadField(std::uint32_t field) const = 0;
};
}
