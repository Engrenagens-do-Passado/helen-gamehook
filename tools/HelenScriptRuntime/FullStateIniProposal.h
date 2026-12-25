#pragma once
#include "LiveIniGrant.h"
#include <span>

namespace helen::script {
class NumericStateCodec;
/** @brief Validates full encoded baseline/proposal states against native field authority without writing files or invoking engine code. */
class FullStateIniProposal final {
private:
    /** @brief Required immutable native field approval; must outlive this validator. */
    const LiveIniGrant& Grant;
public:
    /** @brief Borrows an already validated field/mask declaration, not a worker-selected schema. */
    explicit FullStateIniProposal(const LiveIniGrant& grant);
    /** @brief Requires exact state sizes, all field domains and an exact authorized change mask; returns only fixed-key edits. */
    std::vector<helen::IniValueEdit> Build(std::span<const double> baseline, std::span<const double> proposal) const;
    /** @brief Validates a requested normalized prefix against independently captured native state, then validates the complete encoded proposal.
     * The codec and field order are native-approved metadata. Captured trailing fields remain authoritative, never inferred from menu values.
     * Read aliases are canonicalized only in the prefix; no state is written and no missing captured field is synthesized.
     */
    std::vector<helen::IniValueEdit> BuildFromMenuBaseline(const NumericStateCodec& codec,
        std::span<const double> captured, std::span<const double> menu, std::span<const double> proposal) const;
    /** @brief Validates a full mask/baseline/draft/auxiliary request against fresh native state and its exact worker proposal before returning fixed-key edits.
     * The final approved field is auxiliary; preceding fields use the codec. Auxiliary changes require a changed direct field in native-approved derivedTriggers.
     * The caller validates event/ticket/generation identity separately. No proposal may alter the encoded requested draft or exceed the request's direct-field mask.
     */
    std::vector<helen::IniValueEdit> BuildFromRequest(const NumericStateCodec& codec,std::span<const double> captured,
        std::span<const double> request,std::span<const double> proposal,std::uint32_t derivedTriggers) const;
};
}
