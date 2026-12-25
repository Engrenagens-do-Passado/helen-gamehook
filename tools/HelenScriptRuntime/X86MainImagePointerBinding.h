#pragma once
#include <cstdint>
#include <string_view>
#include <thread>

namespace helen { class JsonValue; }
namespace helen::script {
/** @brief Native-only x86 main-image pointer slot; readability checks do not establish receiver type or prevent destruction. */
class X86MainImagePointerBinding final {
private:
    /** @brief Required four-byte slot location relative to the approved executable image. */
    const std::uint32_t Rva;
    /** @brief Thread permitted to observe engine-owned state; the recipe must establish engine-thread identity. */
    const std::thread::id Owner;
public:
    /** @brief Parses exactly one bounded RVA member and refuses non-x86 hosts. */
    static X86MainImagePointerBinding Parse(std::string_view json);
    /** @brief Parses a nested descriptor already bounded by its enclosing approved recipe. */
    static X86MainImagePointerBinding Parse(const JsonValue& value);
    /** @brief Reads a nonnull pointer from the complete approved slot; the caller must exclude concurrent object destruction. */
    void* Capture() const;
    /** @brief Rejects a missing or changed required receiver without updating the caller's baseline. */
    void RequireSame(void* expected) const;
private:
    /** @brief Captures owner-thread identity without dereferencing the declared slot. */
    explicit X86MainImagePointerBinding(std::uint32_t rva);
    /** @brief Allows only ordinary readable data protections, excluding guard and executable pages. */
    static bool IsReadableData(unsigned long protection);
};
}
