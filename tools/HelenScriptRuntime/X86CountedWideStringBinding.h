#pragma once
#include "X86MainImagePointerBinding.h"
#include "X86VtableBinding.h"
#include <string>
#include <string_view>

namespace helen::script {
/** @brief Reads one engine-owned x86 pointer/count/capacity UTF-16 field; recipe must independently prove object type and lifetime. */
class X86CountedWideStringBinding final {
private:
    /** @brief Native main-image owner slot with construction-thread access control. */
    const X86MainImagePointerBinding Owner;
    /** @brief Required object table/method identity, verified before and after reading the counted field. */
    const X86VtableBinding Vtable;
    /** @brief Aligned field offset of the 12-byte pointer/count/capacity header. */
    const std::uint32_t DataOffset;
    /** @brief Maximum readable code units including the mandatory final terminator. */
    const std::uint32_t MaximumCount;
public:
    /** @brief Parses the exact bounded layout without reading engine memory. */
    static X86CountedWideStringBinding Parse(std::string_view json);
    /** @brief Captures a nonempty string and rejects stale owner/header or malformed counted data. */
    std::wstring Capture() const;
private:
    /** @brief Retains validated descriptors without dereferencing the engine-owned object. */
    X86CountedWideStringBinding(X86MainImagePointerBinding owner, X86VtableBinding vtable, std::uint32_t dataOffset, std::uint32_t maximumCount);
    /** @brief Copies only a complete bounded ordinary readable data range; no SEH suppression or fallback. */
    static void ReadData(std::uintptr_t address, void* output, std::size_t bytes);
};
}
