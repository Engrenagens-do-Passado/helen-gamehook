#include "IniNumericBinding.h"
#include <cmath>
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace helen::script {
IniNumericBinding::IniNumericBinding(std::wstring section, std::wstring key, std::int32_t minimum,
    std::int32_t maximum, IniNumberFormat format, std::optional<std::vector<std::int32_t>> choices)
    : Section(std::move(section)), Key(std::move(key)), Minimum(minimum), Maximum(maximum), Format(format), Choices(std::move(choices)) {
    (void)helen::IniValueEdit(Section, Key, L"0");
    if (Minimum > Maximum || (Format != IniNumberFormat::Integer && Format != IniNumberFormat::Boolean) ||
        (Format == IniNumberFormat::Boolean && (Minimum < 0 || Maximum > 1))) {
        throw std::invalid_argument("INI binding requires ordered bounds and an approved numeric format");
    }
    if (Choices) {
        if (Choices->empty() || Choices->size() > 64) { throw std::invalid_argument("INI choices require one to 64 values"); }
        for (std::size_t index = 0; index < Choices->size(); ++index) {
            const std::int32_t choice = (*Choices)[index];
            if (choice < Minimum || choice > Maximum ||
                std::find(Choices->begin(), Choices->begin() + index, choice) != Choices->begin() + index) {
                throw std::invalid_argument("INI choices must be unique and within the declared range");
            }
        }
    }
}
IniNumberFormat IniNumericBinding::GetFormat() const { return Format; }
helen::IniValueEdit IniNumericBinding::Encode(double value) const {
    if (!std::isfinite(value) || std::trunc(value) != value || value < Minimum || value > Maximum) {
        throw std::invalid_argument("INI proposal is outside the approved integral field range");
    }
    if (Choices && std::find(Choices->begin(), Choices->end(), static_cast<std::int32_t>(value)) == Choices->end()) {
        throw std::invalid_argument("INI proposal is not a declared choice");
    }
    const std::wstring encoded = Format == IniNumberFormat::Boolean ? (value == 0 ? L"False" : L"True") :
        std::to_wstring(static_cast<std::int32_t>(value));
    return helen::IniValueEdit(Section, Key, encoded);
}
}
