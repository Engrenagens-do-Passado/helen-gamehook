#pragma once
#include <cstdint>
#include <vector>

namespace helen::script {
/** @brief Immutable native x86 return-slot pattern; offsets and engine return identities come from approved bindings, never hardcoded game frames. */
class X86ReturnChain final {
private:
    /** @brief Strictly increasing aligned slot offsets; final slot is the live native wrapper anchor. */
    const std::vector<std::uint32_t> Offsets;
    /** @brief Exact resolved engine return addresses, excluding the dynamically supplied wrapper return address. */
    const std::vector<std::uint32_t> Returns;
public:
    /** @brief Requires one to fifteen nonzero engine returns and one additional aligned anchor slot within a 4 KiB frame bound. */
    X86ReturnChain(std::vector<std::uint32_t> offsets, std::vector<std::uint32_t> returns);
    /** @brief Checks the complete bounded DWORD pattern and exact outer anchor without allocation, calls to engine code or unguarded memory dereferences. */
    bool Matches(std::uintptr_t frame, std::uintptr_t anchor, std::uintptr_t stackLimit,
        std::uintptr_t stackBase, std::uintptr_t wrapperReturn) const noexcept;
};
}
