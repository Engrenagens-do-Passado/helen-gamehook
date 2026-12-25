#include "X86RefreshDecisionBridge.h"
#include "X86RefreshActivation.h"
#include <windows.h>
#include <array>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
/** @brief Keeps native machine-state assertions active in Release. */
void Require(bool value) { if (!value) { throw std::runtime_error("Refresh decision bridge fixture failed"); } }
#if defined(_M_IX86)
/** @brief First entry discovers owned native labels without entering an unprepared bridge. */
bool Warmup = true;
/** @brief Exact owned TEST/JE site recorded by the assembly fixture. */
std::uintptr_t Site = 0;
/** @brief Owned original branch target recorded before preparation. */
std::uintptr_t Skip = 0;
/** @brief Owned fallthrough target recorded before preparation. */
std::uintptr_t Rebuild = 0;
/** @brief Prepared native JMP entry; unavailable until exact metadata validation succeeds. */
std::uintptr_t Bridge = 0;
/** @brief Requested original EAX decision value. */
unsigned Input = 0;
/** @brief Actual branch reached by the fixture. */
unsigned Branch = 0;
/** @brief Required current-stack frame supplied to the bridge as the original EBP. */
std::uintptr_t Frame = 0;
/** @brief Required native renderer supplied to the bridge as the original EBX. */
std::uintptr_t Renderer = 0;
/** @brief Owned renderer with device identity at offset 16. */
std::array<std::uint32_t,5> RendererBytes{0,0,0,0,22};
/** @brief Before/after EAX, EBX, ECX, EDX, ESI, EDI, EBP, ESP and defined TEST flags. */
unsigned Before[9]{};
/** @brief Captured destination machine state. */
unsigned After[9]{};
/** @brief Caller floating-point state restored before leaving the assembly fixture. */
alignas(16) unsigned char OriginalFx[512]{};
/** @brief Seeded floating-point and SIMD state at bridge entry. */
alignas(16) unsigned char BeforeFx[512]{};
/** @brief Floating-point and SIMD state observed at the actual destination. */
alignas(16) unsigned char AfterFx[512]{};
/** @brief Nonzero XMM sentinel exercises preservation across the native callback. */
alignas(16) unsigned Pattern[4]{0x12345678,0x98765432,0xdeadbeef,0x11223344};
/** @brief Enters the real bridge by JMP, keeping a real compatible original TEST/near-JE site as owned evidence. */
__declspec(naked) void RunBridge() {
    __asm {
        pushfd
        pushad
        fxsave OriginalFx
        mov eax, offset OriginalDecision
        mov Site, eax
        mov eax, offset Skipped
        mov Skip, eax
        mov eax, offset Rebuilt
        mov Rebuild, eax
        cmp Warmup, 0
        jne Finished
        jmp Seed
    Skipped:
        mov Branch, 0
        jmp Capture
    Seed:
        fninit
        fld1
        movdqa xmm0, Pattern
        movdqa xmm1, Pattern
        movdqa xmm2, Pattern
        movdqa xmm3, Pattern
        movdqa xmm4, Pattern
        movdqa xmm5, Pattern
        movdqa xmm6, Pattern
        movdqa xmm7, Pattern
        mov eax, Input
        mov ebx, Renderer
        mov ecx, 22334455h
        mov edx, 33445566h
        mov esi, 44556677h
        mov edi, 55667788h
        mov ebp, Frame
        std
        test eax, eax
        mov Before[0], eax
        mov Before[4], ebx
        mov Before[8], ecx
        mov Before[12], edx
        mov Before[16], esi
        mov Before[20], edi
        mov Before[24], ebp
        mov Before[28], esp
        pushfd
        pop Before[32]
        fxsave BeforeFx
        jmp dword ptr [Bridge]
    OriginalDecision:
        test eax, eax
        jz Skipped
    Rebuilt:
        mov Branch, 1
        jmp Capture
    Capture:
        mov After[0], eax
        mov After[4], ebx
        mov After[8], ecx
        mov After[12], edx
        mov After[16], esi
        mov After[20], edi
        mov After[24], ebp
        mov After[28], esp
        pushfd
        pop After[32]
        fxsave AfterFx
    Finished:
        fxrstor OriginalFx
        popad
        popfd
        ret
    }
}
/** @brief Creates exact native metadata from owned code labels; never patches or invokes the original decision site. */
helen::script::X86RefreshDefinition Definition(unsigned deviceOffset = 16) {
    const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    std::array<unsigned char,8> bytes{};
    std::memcpy(bytes.data(),reinterpret_cast<const void*>(Site),bytes.size());
    std::string hex;
    for (unsigned char value : bytes) { hex += "0123456789abcdef"[value >> 4]; hex += "0123456789abcdef"[value & 15]; }
    return helen::script::X86RefreshDefinition::Parse("{\"site\":{\"rva\":"+std::to_string(Site-base)+
        ",\"expectedBytes\":\""+hex+"\"},\"skipRva\":"+std::to_string(Skip-base)+",\"rebuildRva\":"+std::to_string(Rebuild-base)+
        ",\"deviceOffset\":"+std::to_string(deviceOffset)+",\"returnRvas\":["+std::to_string(Rebuild-base)+"],\"frameOffsets\":[4,12]}");
}
/** @brief Compares exact destination and defined machine state; TEST leaves AF undefined. */
void Check(unsigned input, unsigned branch) {
    Input = input;
    RunBridge();
    Require(Branch == branch);
    for (unsigned index = 0; index < 8; ++index) { Require(Before[index] == After[index]); }
    Require(((Before[8] ^ After[8]) & ~0x10u) == 0);
    Require(std::memcmp(BeforeFx,AfterFx,28) == 0);
    for (unsigned index = 0; index < 8; ++index) { Require(std::memcmp(BeforeFx+32+index*16,AfterFx+32+index*16,10) == 0); }
    Require(std::memcmp(BeforeFx+160,AfterFx+160,128) == 0);
}
/** @brief Checks preparation, normal/forced/refused decisions and once-only activation against the actual bridge. */
void Run() {
    using namespace helen::script;
    RunBridge();
    Warmup = false;
    const auto definition = Definition();
    bool notReady = false;
    try { X86RefreshDecisionBridge::RequirePrepared(definition); } catch (const std::logic_error&) { notReady = true; }
    Require(notReady);
    const auto invalid = X86RefreshDefinition::Parse(R"({"site":{"rva":100,"expectedBytes":"85c00f8401000000"},"skipRva":109,"rebuildRva":108,"deviceOffset":16,"returnRvas":[109],"frameOffsets":[4,12]})");
    bool invalidRefused = false;
    try { (void)X86RefreshDecisionBridge::Prepare(invalid); } catch (const std::runtime_error&) { invalidRefused = true; }
    Require(invalidRefused);
    Bridge = X86RefreshDecisionBridge::Prepare(definition);
    X86RefreshDecisionBridge::RequirePrepared(definition);
    bool mismatch = false;
    try { X86RefreshDecisionBridge::RequirePrepared(Definition(20)); } catch (const std::logic_error&) { mismatch = true; }
    Require(mismatch);
    bool duplicate = false;
    try { (void)X86RefreshDecisionBridge::Prepare(definition); } catch (const std::logic_error&) { duplicate = true; }
    Require(duplicate);
    const auto chain = definition.ResolveReturnChain();
    std::array<std::uint32_t,4> words{0,static_cast<std::uint32_t>(Rebuild),0,55};
    Frame = reinterpret_cast<std::uintptr_t>(words.data());
    Renderer = reinterpret_cast<std::uintptr_t>(RendererBytes.data());
    Check(0,0); Check(1,1); Check(0x80000000u,1);
    Renderer = 1;
    Check(0,0);
    Renderer = reinterpret_cast<std::uintptr_t>(RendererBytes.data());
    {
        X86RefreshActivation activation(chain,Renderer,22);
        Require(X86RefreshActivation::Publish(&activation,Frame+12,55));
        words[1] = 1;
        Check(0,0);
        words[1] = static_cast<std::uint32_t>(Rebuild);
        RendererBytes[4]=23;
        Check(0,0);
        RendererBytes[4]=22;
        Check(0,1);
        Require(activation.WasConsumed());
        Check(0,0);
    }
    Check(0,0);
    {
        X86RefreshActivation activation(chain,Renderer,22);
        Require(X86RefreshActivation::Publish(&activation,Frame+12,55));
        Check(1,1);
        Require(activation.WasConsumed());
        Check(0,0);
    }
}
#else
/** @brief Non-x86 builds retain parsing but refuse native bridge preparation. */
void Run() {
    const auto definition = helen::script::X86RefreshDefinition::Parse(R"({"site":{"rva":100,"expectedBytes":"85c00f8401000000"},"skipRva":109,"rebuildRva":108,"deviceOffset":16,"returnRvas":[109],"frameOffsets":[4,12]})");
    bool refused = false;
    try { (void)helen::script::X86RefreshDecisionBridge::Prepare(definition); } catch (const std::runtime_error&) { refused = true; }
    Require(refused);
}
#endif
}
/** @brief Tests only owned native code/data, suppressing crash dialogs. */
int main() {
    SetErrorMode(0x8003);
    try { Run(); std::cout << "X86_REFRESH_DECISION_BRIDGE_PASS\n"; return 0; }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
