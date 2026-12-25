#include "X86RefreshDecisionBridge.h"
#include "X86RefreshActivation.h"
#include <atomic>
#include <limits>
#include <stdexcept>

namespace {
#if defined(_M_IX86)
/** @brief Claims immutable process-lifetime publication after all throwing validation. */
std::atomic<bool> Claimed{false};
/** @brief Release/acquire gate for descriptor identity readers. */
std::atomic<bool> Ready{false};
/** @brief Original native branch destinations, immutable before any entry is exposed. */
std::uintptr_t SkipTarget = 0;
/** @brief Original fallthrough destination used by normal and forced rebuilds. */
std::uintptr_t RebuildTarget = 0;
/** @brief Bound site identity used without rereading installed code. */
std::uint32_t SiteRva = 0;
/** @brief Bound original skip RVA. */
std::uint32_t SkipRva = 0;
/** @brief Bound original fallthrough RVA. */
std::uint32_t RebuildRva = 0;
/** @brief Approved renderer device field offset, never supplied by a worker. */
std::uint32_t DeviceOffset = 0;
/** @brief Refuses idle or mismatched renderers before any memory read; consumes only the current thread's exact native activation. */
bool __cdecl ConsumeDecision(std::uintptr_t frame, std::uintptr_t renderer) noexcept {
    if (!helen::script::X86RefreshActivation::ExpectsRenderer(renderer) ||
        renderer > std::numeric_limits<std::uintptr_t>::max() - DeviceOffset) { return false; }
    std::uint32_t device = 0;
    SIZE_T read = 0;
    if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(renderer + DeviceOffset),
        &device, sizeof(device), &read) || read != sizeof(device)) { return false; }
    return helen::script::X86RefreshActivation::Consume(frame, renderer, device);
}
#endif
}

namespace helen::script {
std::uintptr_t X86RefreshDecisionBridge::Prepare(const X86RefreshDefinition& definition) {
#if defined(_M_IX86)
    (void)definition.Site.Resolve();
    const std::uintptr_t skip = definition.ResolveSkip();
    const std::uintptr_t rebuild = definition.ResolveRebuild();
    (void)definition.ResolveReturnChain();
    bool expected = false;
    if (!Claimed.compare_exchange_strong(expected, true)) { throw std::logic_error("Refresh bridge already prepared"); }
    SkipTarget = skip;
    RebuildTarget = rebuild;
    SiteRva = definition.Site.Rva;
    SkipRva = definition.SkipRva;
    RebuildRva = definition.RebuildRva;
    DeviceOffset = definition.DeviceOffset;
    Ready.store(true, std::memory_order_release);
    return reinterpret_cast<std::uintptr_t>(&Entry);
#else
    (void)definition;
    throw std::runtime_error("Refresh decision bridge requires x86");
#endif
}

void X86RefreshDecisionBridge::RequirePrepared(const X86RefreshDefinition& definition) {
#if defined(_M_IX86)
    if (!Ready.load(std::memory_order_acquire) || SiteRva != definition.Site.Rva ||
        SkipRva != definition.SkipRva || RebuildRva != definition.RebuildRva || DeviceOffset != definition.DeviceOffset) {
        throw std::logic_error("Refresh bridge definition is not prepared");
    }
#else
    (void)definition;
    throw std::runtime_error("Refresh decision bridge requires x86");
#endif
}

#if defined(_M_IX86)
__declspec(naked) void X86RefreshDecisionBridge::Entry() {
    __asm {
        pushfd
        pushad
        mov ebx, esp
        sub esp, 528
        and esp, -16
        fxsave [esp]
        cld
        sub esp, 16
        mov [esp], ebp
        mov eax, [ebx+16]
        mov [esp+4], eax
        call ConsumeDecision
        add esp, 16
        test al, al
        jnz Forced
        fxrstor [esp]
        mov esp, ebx
        popad
        popfd
        test eax, eax
        jz Skipped
        jmp dword ptr [RebuildTarget]
    Forced:
        fxrstor [esp]
        mov esp, ebx
        popad
        popfd
        test eax, eax
        jmp dword ptr [RebuildTarget]
    Skipped:
        jmp dword ptr [SkipTarget]
    }
}
#endif
}
