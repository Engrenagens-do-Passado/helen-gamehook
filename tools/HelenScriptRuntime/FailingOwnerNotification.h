#pragma once
#include "OwnerThreadNotification.h"
#include <stdexcept>

namespace helen::script::tests {
/** @brief Native fixture notification deliberately fails after handoff publication to verify cancellation and exception preservation. */
class FailingOwnerNotification final : public OwnerThreadNotification {
public:
    /** @brief Simulates an unavailable native delivery endpoint, never entering the owner's operation. */
    void Notify() const override { throw std::runtime_error("fixture notification failure"); }
};
}
