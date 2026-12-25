#pragma once
#include "IniNumericBinding.h"
#include <vector>
namespace helen { class JsonValue; }
namespace helen::script {
/** @brief Immutable host approval for selected numeric fields of a pack-owned session route, never an arbitrary path. */
class LiveIniGrant final {
public:
    /** @brief Exact route identifier resolved only against this pack's declared redirect/read-copy resources. */
    const std::string Route;
    /** @brief Nonzero subset of the ordered field indices permitted for this operation. */
    const std::uint32_t AllowedMask;
    /** @brief One to 31 immutable named numeric field grants with no case-insensitive duplicates. */
    const std::vector<IniNumericBinding> Fields;
    /** @brief Requires the exact session-only schema, valid mask and bounded unique fields. */
    explicit LiveIniGrant(const JsonValue& value);
private:
    /** @brief Decodes exact named field schemas and rejects invalid numeric/profile formats before native activation. */
    static std::vector<IniNumericBinding> ReadFields(const JsonValue& value);
    /** @brief Preserves absent range-only semantics; a present choices array must contain bounded signed integers. */
    static std::optional<std::vector<std::int32_t>> ReadChoices(const JsonValue& field);
};
}
