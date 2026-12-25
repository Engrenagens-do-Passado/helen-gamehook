#pragma once
#include <HelenHook/JsonValue.h>
#include <HelenHook/PrimitiveRecordLayout.h>
#include <memory>
#include <string>

namespace helen {
/** @brief Immutable pack description of a numeric x86 vtable callback; declares layout only, never grants worker or hook authority. */
class X86ExternalInterfaceDefinition final {
public:
    /** @brief Exact shared interface identity used to reject incompatible declarations across packs. */
    const std::string Id;
    /** @brief Layout of each contiguous borrowed callback argument record. */
    const PrimitiveRecordLayout Arguments;
    /** @brief Layout of the engine-owned primitive result, writable only when empty or already numeric. */
    const PrimitiveRecordLayout Result;
    /** @brief Bounded byte displacement from the callback movie object to its result record. */
    const std::size_t ResultOffset;
    /** @brief Bounded vtable slot for forwarding unowned names with the original thiscall ABI. */
    const std::size_t OriginalMethodIndex;
    /** @brief Parses the exact six-field x86-vtable schema; throws invalid_argument on unsupported, missing, coercible or unsafe data. */
    static std::shared_ptr<const X86ExternalInterfaceDefinition> Parse(const JsonValue& value);
    /** @brief Compares every semantic field; matching IDs alone never establish layout compatibility. */
    bool IsEquivalent(const X86ExternalInterfaceDefinition& other) const noexcept;
private:
    /** @brief Constructs only from strictly parsed bounded fields and validated record layouts. */
    X86ExternalInterfaceDefinition(std::string id, PrimitiveRecordLayout arguments,
        PrimitiveRecordLayout result, std::size_t resultOffset, std::size_t originalMethodIndex);
};
}
