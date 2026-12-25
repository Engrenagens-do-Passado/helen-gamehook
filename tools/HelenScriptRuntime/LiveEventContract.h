#pragma once
#include "LiveNumberConstraint.h"
#include <cstdint>
#include <span>
#include <vector>

namespace helen::script {
/** @brief Immutable host-selected event identity and exact input/output constraints, independent of script declarations. */
class LiveEventContract final {
private:
    /** @brief Nonzero identifier that selects one approved operation, never a pointer or arbitrary function address. */
    const std::uint32_t EventId;
    /** @brief Exact ordered constraints for host-produced event values. */
    const std::vector<LiveNumberConstraint> Inputs;
    /** @brief Exact ordered constraints for a worker proposal before any native resource operation may consider it. */
    const std::vector<LiveNumberConstraint> Outputs;
public:
    /** @brief Requires a nonzero identifier and independently bounded input/output arities. */
    LiveEventContract(std::uint32_t id, std::vector<LiveNumberConstraint> inputs, std::vector<LiveNumberConstraint> outputs);
    /** @brief Returns the fixed host-owned event identity. */
    std::uint32_t Id() const noexcept;
    /** @brief Rejects wrong input arity or any input violating its declared constraint. */
    void ValidateInputs(std::span<const double> values) const;
    /** @brief Rejects wrong result arity or any proposal violating its declared constraint. */
    void ValidateOutputs(std::span<const double> values) const;
private:
    /** @brief Enforces the entire exact vector contract without partial publication or value coercion. */
    static void Validate(std::span<const double> values, const std::vector<LiveNumberConstraint>& constraints);
};
}
