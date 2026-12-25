#include "X86RefreshActivation.h"
#include "X86AnchoredResize.h"
#include <windows.h>
#include <array>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <thread>

namespace {
/** @brief Keeps release fixture checks enabled without dialogs. */
void Require(bool value) { if (!value) { throw std::runtime_error("Generic refresh activation fixture failed"); } }
/** @brief Releases only the fixture's reserved unreadable page and checks cleanup. */
void ReleasePage(void* page) { if (page && !VirtualFree(page,0,MEM_RELEASE)) { std::terminate(); } }
#if defined(_M_IX86)
/** @brief Captured static return address of the owned surrogate's probe call. */
std::uint32_t EngineReturn = 0;
/** @brief Warmup discovers the compiled return label without entering a probe. */
bool Warmup = true;
/** @brief Distinguishes recursive surrogate visits for assertions, never for activation matching. */
unsigned Depth = 0;
/** @brief Counts outer observations actually consumed by the generic controller. */
unsigned Accepted = 0;
/** @brief Counts nested visits refused by the exact native anchor. */
unsigned NestedRejected = 0;
/** @brief Verifies both surrogate frames reached the native matcher. */
unsigned Visits = 0;
/** @brief Causes a C++ exception inside the owned native call chain. */
bool ThrowInside = false;
/** @brief Detects incorrect register/stack arguments without throwing through a no-throw callback. */
unsigned ArgumentErrors = 0;
/** @brief Cleanup must not run for a wrapper call refused before publication. */
unsigned RefusedClears = 0;
/** @brief Refuses native publication before the surrogate can execute. */
bool __cdecl RefusePublish(void*, std::uintptr_t, std::uintptr_t) noexcept { return false; }
/** @brief Counts forbidden cleanup of a never-published context. */
void __cdecl CountRefusedClear(void*) noexcept { ++RefusedClears; }
/** @brief Owned thiscall-compatible surrogate, declared before recursive calls. */
void __fastcall ResizeSurrogate(void* owner, void*, unsigned width, unsigned height, int fullscreen, int x, int y);
/** @brief Checks actual native argument placement; a wrong ABI cannot pass through a skipped matcher. */
void __cdecl CheckArguments(void* owner, unsigned width, unsigned height, int fullscreen, int x, int y) {
    if (owner != reinterpret_cast<void*>(11) || width != 64 || height != 64 || fullscreen != 0 || x != -1 || y != -1) { ++ArgumentErrors; }
}
/** @brief Executes one recursive stock-style call with the same return sites, or raises an owned unwind test. */
void __cdecl MaybeNested() {
    if (ThrowInside) { throw 42; }
    if (Depth == 0) {
        ++Depth;
        ResizeSurrogate(reinterpret_cast<void*>(11),nullptr,64,64,0,-1,-1);
        --Depth;
    }
}
/** @brief Observes the actual probe EBP and rejects a second consumption on the exact same frame. */
void __cdecl Observe(std::uintptr_t frame) noexcept {
    ++Visits;
    const bool consumed = helen::script::X86RefreshActivation::Consume(frame,11,22);
    if (Depth == 0 && consumed) { ++Accepted; }
    if (Depth == 1 && !consumed) { ++NestedRejected; }
    if (helen::script::X86RefreshActivation::Consume(frame,11,22)) { ++ArgumentErrors; }
}
/** @brief Supplies a real EBP-framed inner call; its caller return is offset 4 and the outer anchor offset 12. */
__declspec(naked) void Probe() {
    __asm {
        push ebp
        mov ebp, esp
        push ebp
        call Observe
        add esp, 4
        pop ebp
        ret
    }
}
/** @brief Builds the actual two-frame return chain and performs callee cleanup of five x86 arguments. */
__declspec(naked) void __fastcall ResizeSurrogate(void*, void*, unsigned, unsigned, int, int, int) {
    __asm {
        push ebp
        mov ebp, esp
        push dword ptr [ebp+24]
        push dword ptr [ebp+20]
        push dword ptr [ebp+16]
        push dword ptr [ebp+12]
        push dword ptr [ebp+8]
        push ecx
        call CheckArguments
        add esp, 24
        mov eax, offset AfterProbe
        mov EngineReturn, eax
        cmp Warmup, 0
        jne Finished
        call MaybeNested
        call Probe
    AfterProbe:
    Finished:
        pop ebp
        ret 20
    }
}
/** @brief Exercises real wrapper publication, recursive exclusion, normal clearing and C++ unwinding. */
void Connected() {
    using namespace helen::script;
    ResizeSurrogate(reinterpret_cast<void*>(11),nullptr,64,64,0,-1,-1);
    Warmup = false;
    const X86ReturnChain chain({4,12},{EngineReturn});
    Require(!X86AnchoredResize::Invoke(reinterpret_cast<X86AnchoredResize::Resize>(&ResizeSurrogate),reinterpret_cast<void*>(11),
        64,64,0,nullptr,RefusePublish,CountRefusedClear));
    Require(Visits == 0 && RefusedClears == 0 && ArgumentErrors == 0);
    {
        X86RefreshActivation activation(chain,11,22);
        Require(X86AnchoredResize::Invoke(reinterpret_cast<X86AnchoredResize::Resize>(&ResizeSurrogate),reinterpret_cast<void*>(11),
            64,64,0,&activation,X86RefreshActivation::Publish,X86RefreshActivation::Clear));
        Require(activation.WasConsumed() && !X86RefreshActivation::ExpectsRenderer(11));
        Require(Visits == 2 && Accepted == 1 && NestedRejected == 1 && ArgumentErrors == 0);
    }
    ThrowInside = true;
    bool caught = false;
    try {
        X86RefreshActivation activation(chain,11,22);
        (void)X86AnchoredResize::Invoke(reinterpret_cast<X86AnchoredResize::Resize>(&ResizeSurrogate),reinterpret_cast<void*>(11),
            64,64,0,&activation,X86RefreshActivation::Publish,X86RefreshActivation::Clear);
    } catch (int value) { caught = value == 42; }
    ThrowInside = false;
    Require(caught && !X86RefreshActivation::ExpectsRenderer(11) && Visits == 2 && ArgumentErrors == 0);
}
#endif
/** @brief Exercises exact bounded return-chain matching on owned DWORD storage. */
void Run() {
    using namespace helen::script;
    const X86ReturnChain chain({4,12,76,132,204},{11,22,33,44});
    std::array<std::uint32_t,52> words{};
    words[1]=11; words[3]=22; words[19]=33; words[33]=44; words[51]=55;
    const auto frame = reinterpret_cast<std::uintptr_t>(words.data());
    const auto end = frame+sizeof(words);
    Require(chain.Matches(frame,frame+204,frame,end,55));
    Require(!chain.Matches(frame,frame+200,frame,end,55));
    Require(!chain.Matches(frame+1,frame+205,frame,end,55));
    Require(!chain.Matches(frame,frame+204,frame,end-1,55));
    Require(!chain.Matches(frame,frame+204,frame,end,0));
    const std::unique_ptr<void,decltype(&ReleasePage)> inaccessible(VirtualAlloc(nullptr,4096,MEM_RESERVE | MEM_COMMIT,PAGE_NOACCESS),ReleasePage);
    Require(inaccessible.get() != nullptr);
    const auto unavailableFrame = reinterpret_cast<std::uintptr_t>(inaccessible.get());
    Require(!chain.Matches(unavailableFrame,unavailableFrame+204,unavailableFrame,unavailableFrame+4096,55));
    for (std::size_t index : {1u,3u,19u,33u,51u}) {
        ++words[index];
        Require(!chain.Matches(frame,frame+204,frame,end,55));
        --words[index];
    }
    bool badLayout = false;
    try { (void)X86ReturnChain({4,12,12},{11,22}); } catch (const std::invalid_argument&) { badLayout = true; }
    Require(badLayout);
    for (const auto& offsets : std::vector<std::vector<std::uint32_t>>{{},{0,4},{4,4},{4,6},{4,4096},{4,8,12}}) {
        bool rejected = false;
        try { (void)X86ReturnChain(offsets,{11}); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
    bool missingReturn = false;
    try { (void)X86ReturnChain({4,8},{0}); } catch (const std::invalid_argument&) { missingReturn = true; }
    Require(missingReturn);
#if defined(_M_IX86)
    Require(!X86RefreshActivation::ExpectsRenderer(123));
    {
        X86RefreshActivation activation(chain,123,456);
        Require(X86RefreshActivation::Publish(&activation,frame+204,55));
        Require(X86RefreshActivation::ExpectsRenderer(123) && !X86RefreshActivation::ExpectsRenderer(124));
        Require(!X86RefreshActivation::Publish(&activation,frame+204,55));
        bool nested = false;
        try { X86RefreshActivation other(chain,123,456); } catch (const std::logic_error&) { nested = true; }
        Require(nested);
        bool foreignRejected = false;
        std::thread foreign([&] { foreignRejected = !X86RefreshActivation::Consume(frame,123,456) && !X86RefreshActivation::Publish(&activation,frame+204,55); });
        foreign.join();
        Require(foreignRejected);
        Require(!X86RefreshActivation::Consume(frame,123,457));
        words[19]=34;
        Require(!X86RefreshActivation::Consume(frame,123,456));
        words[19]=33;
        Require(X86RefreshActivation::Consume(frame,123,456));
        Require(!X86RefreshActivation::Consume(frame,123,456) && activation.WasConsumed());
        X86RefreshActivation::Clear(&activation);
        Require(!X86RefreshActivation::ExpectsRenderer(123) && activation.WasConsumed());
        Require(!X86RefreshActivation::Publish(&activation,frame+204,55));
    }
    try {
        X86RefreshActivation activation(chain,123,456);
        Require(X86RefreshActivation::Publish(&activation,frame+204,55));
        throw 42;
    } catch (int value) { Require(value == 42); }
    Require(!X86RefreshActivation::ExpectsRenderer(123) && !X86RefreshActivation::Consume(frame,123,456));
    Connected();
#else
    bool unsupported = false;
    try { X86RefreshActivation activation(chain,123,456); } catch (const std::runtime_error&) { unsupported = true; }
    Require(unsupported);
#endif
}
}
/** @brief Uses only owned stack data and suppresses crash dialogs for this process. */
int main() {
    SetErrorMode(0x8003);
    try { Run(); std::cout << "X86_REFRESH_ACTIVATION_PASS\n"; return 0; }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
