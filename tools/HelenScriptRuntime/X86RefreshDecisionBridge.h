#pragma once
#include "X86RefreshDefinition.h"

namespace helen::script {
/** @brief Immutable native x86 decision bridge; preparation grants no permission to patch code or invoke engine functions. */
class X86RefreshDecisionBridge final {
public:
    /** @brief Validates native destinations and publishes them once; caller must separately establish startup exclusion and permanent module lifetime before installing the returned JMP entry. */
    static std::uintptr_t Prepare(const X86RefreshDefinition& definition);
    /** @brief Requires previously published matching site, destinations and device layout without rereading a potentially installed splice. */
    static void RequirePrepared(const X86RefreshDefinition& definition);
private:
#if defined(_M_IX86)
    /** @brief JMP-only entry preserving general registers and x87/SSE state while reproducing TEST flags; does not preserve AVX upper state. */
    static void Entry();
#endif
};
}
