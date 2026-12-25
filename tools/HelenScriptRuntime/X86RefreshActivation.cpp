#include "X86RefreshActivation.h"
#include <limits>
#include <stdexcept>

namespace helen::script {
thread_local X86RefreshActivation* X86RefreshActivation::Active = nullptr;
X86RefreshActivation::X86RefreshActivation(const X86ReturnChain& chain, std::uintptr_t renderer, std::uintptr_t device)
    : Chain(chain), Renderer(renderer), Device(device), Owner(GetCurrentThreadId()) {
    if (Active != nullptr) { throw std::logic_error("Nested native refresh activation is not allowed"); }
    if (Renderer == 0 || Device == 0) { throw std::invalid_argument("Native refresh requires renderer and device identities"); }
#if !defined(_M_IX86)
    throw std::runtime_error("Native refresh activation requires an x86 host");
#endif
}
X86RefreshActivation::~X86RefreshActivation() noexcept {
    if (GetCurrentThreadId() != Owner) { std::terminate(); }
    Clear(this);
}
bool __cdecl X86RefreshActivation::Publish(void* context, std::uintptr_t anchor, std::uintptr_t wrapperReturn) noexcept {
    if (context == nullptr || Active != nullptr || wrapperReturn == 0 || wrapperReturn > std::numeric_limits<std::uint32_t>::max()) { return false; }
    auto& activation = *static_cast<X86RefreshActivation*>(context);
    if (activation.Owner != GetCurrentThreadId() || activation.Started || anchor % 4 != 0) { return false; }
    const NT_TIB* const tib = reinterpret_cast<const NT_TIB*>(NtCurrentTeb());
    const auto limit = reinterpret_cast<std::uintptr_t>(tib->StackLimit);
    const auto base = reinterpret_cast<std::uintptr_t>(tib->StackBase);
    if (anchor < limit || anchor >= base || base-anchor < 4) { return false; }
    activation.Anchor = anchor;
    activation.WrapperReturn = wrapperReturn;
    activation.Started = true;
    Active = &activation;
    return true;
}
void __cdecl X86RefreshActivation::Clear(void* context) noexcept {
    if (Active != nullptr && Active == context) {
        Active->Anchor = 0;
        Active->WrapperReturn = 0;
        Active = nullptr;
    }
}
bool X86RefreshActivation::ExpectsRenderer(std::uintptr_t renderer) noexcept { return Active != nullptr && Active->Renderer == renderer; }
bool X86RefreshActivation::Consume(std::uintptr_t frame, std::uintptr_t renderer, std::uintptr_t device) noexcept {
    if (!ExpectsRenderer(renderer) || Active->Device != device || Active->Consumed) { return false; }
    const NT_TIB* const tib = reinterpret_cast<const NT_TIB*>(NtCurrentTeb());
    if (!Active->Chain.Matches(frame,Active->Anchor,reinterpret_cast<std::uintptr_t>(tib->StackLimit),
        reinterpret_cast<std::uintptr_t>(tib->StackBase),Active->WrapperReturn)) { return false; }
    Active->Consumed = true;
    return true;
}
bool X86RefreshActivation::WasConsumed() const {
    if (GetCurrentThreadId() != Owner) { throw std::logic_error("Refresh consumption evidence belongs to the activation thread"); }
    return Consumed;
}
}
