#pragma once
#include <cstdint>
namespace helen::script {
class X86OwnerInt32Binding;
/** @brief Immutable native-only observation retains exact binding/object identity without exposing pointers to script transport. */
class OwnerInt32Snapshot final {
    friend class X86OwnerInt32Binding;
private:
    /** @brief Binding identity must outlive this snapshot and cannot be substituted by an equivalent descriptor. */
    const X86OwnerInt32Binding& Binding;
    /** @brief Observed object identity, borrowed only while the enclosing owner transaction excludes destruction. */
    void* const Object;
    /** @brief Only a validated native capture can create an observation. */
    OwnerInt32Snapshot(const X86OwnerInt32Binding& binding, void* object, std::int32_t value)
        : Binding(binding), Object(object), Value(value) {}
public:
    /** @brief Captured in-domain integer; this is the only value suitable for a scalar script message. */
    const std::int32_t Value;
};
}
