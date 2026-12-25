#pragma once
#include "NativeEventPacket.h"
#include <vector>

namespace helen::script {
/** @brief Trusted transaction phases; native implementations own validation, resources and verified publication. */
class OwnerThreadTransaction {
public:
    /** @brief Releases native resources only after the containing operation has stopped executing. */
    virtual ~OwnerThreadTransaction() = default;
    /** @brief Validates the complete original request/proposal and captures required state without externally visible mutation. */
    virtual void Preflight(const NativeEventPacket& request, std::span<const double> proposal) = 0;
    /** @brief First possibly mutating phase; all subsequent failures imply uncertain integrity, including a partial staging failure. */
    virtual void Stage() = 0;
    /** @brief Executes the prevalidated native changes on the established owner thread without publishing success. */
    virtual void Apply() = 0;
    /** @brief Verifies actual effects and preserved unrelated state; must throw on missing or ambiguous readback. */
    virtual void Verify() = 0;
    /** @brief Returns owned verified numeric state for correlated transport; implementations must not expose a partially committed successful baseline. */
    virtual std::vector<double> Publish() = 0;
};
}
