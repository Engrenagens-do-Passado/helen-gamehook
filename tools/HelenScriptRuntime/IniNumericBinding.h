#pragma once
#include "IniNumberFormat.h"
#include <HelenHook/IniValueEdit.h>
#include <cstdint>
#include <optional>
#include <vector>

namespace helen::script {
/** @brief Immutable native field authority converts only approved integers into one fixed profile assignment. */
class IniNumericBinding final {
public:
    /** @brief Validated fixed section, unavailable for selection by the worker. */
    const std::wstring Section;
    /** @brief Validated fixed key within Section. */
    const std::wstring Key;
private:
    /** @brief Inclusive lower integer bound. */
    const std::int32_t Minimum;
    /** @brief Inclusive upper integer bound. */
    const std::int32_t Maximum;
    /** @brief Exact output spelling selected by the approved host descriptor. */
    const IniNumberFormat Format;
    /** @brief Absence allows the complete declared interval; presence restricts it to a nonempty validated discrete set. */
    const std::optional<std::vector<std::int32_t>> Choices;
public:
    /** @brief Rejects ambiguous identifiers, invalid ranges/formats and empty, duplicate or out-of-range explicit choices; absence retains range-only semantics. */
    IniNumericBinding(std::wstring section, std::wstring key, std::int32_t minimum, std::int32_t maximum, IniNumberFormat format,
        std::optional<std::vector<std::int32_t>> choices = std::nullopt);
    /** @brief Returns the immutable declared representation so native readers can select the matching getter ABI. */
    IniNumberFormat GetFormat() const;
    /** @brief Requires a finite integral value within the range and any explicit choices, then emits a fixed-key assignment. */
    helen::IniValueEdit Encode(double value) const;
};
}
