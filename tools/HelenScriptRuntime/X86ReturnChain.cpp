#include "X86ReturnChain.h"
#include <windows.h>
#include <limits>
#include <stdexcept>
#include <utility>

namespace helen::script {
X86ReturnChain::X86ReturnChain(std::vector<std::uint32_t> offsets, std::vector<std::uint32_t> returns)
    : Offsets(std::move(offsets)), Returns(std::move(returns)) {
    if (Returns.empty() || Returns.size() > 15 || Offsets.size() != Returns.size()+1) {
        throw std::invalid_argument("Return chain requires bounded engine returns and one outer anchor");
    }
    std::uint32_t previous = 0;
    for (std::uint32_t offset : Offsets) {
        if (offset <= previous || offset % 4 != 0 || offset > 4092) { throw std::invalid_argument("Return slots must be ordered aligned offsets inside the frame bound"); }
        previous = offset;
    }
    for (std::uint32_t address : Returns) {
        if (address == 0) { throw std::invalid_argument("Return chain cannot infer missing engine code identities"); }
    }
}
bool X86ReturnChain::Matches(std::uintptr_t frame, std::uintptr_t anchor, std::uintptr_t stackLimit,
    std::uintptr_t stackBase, std::uintptr_t wrapperReturn) const noexcept {
    if (wrapperReturn == 0 || wrapperReturn > std::numeric_limits<std::uint32_t>::max() || frame % 4 != 0 ||
        stackLimit >= stackBase || frame < stackLimit || frame >= stackBase ||
        stackBase-frame < static_cast<std::uintptr_t>(Offsets.back())+4 || anchor != frame+Offsets.back()) { return false; }
    for (std::size_t index = 0; index < Offsets.size(); ++index) {
        const std::uint32_t expected = index < Returns.size() ? Returns[index] : static_cast<std::uint32_t>(wrapperReturn);
        std::uint32_t observed = 0;
        SIZE_T copied = 0;
        if (!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(frame+Offsets[index]),&observed,sizeof(observed),&copied) ||
            copied != sizeof(observed) || observed != expected) { return false; }
    }
    return true;
}
}
