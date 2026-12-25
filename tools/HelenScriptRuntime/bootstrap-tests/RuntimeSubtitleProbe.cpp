#include <windows.h>

/** @brief Retail-compatible x87 splice and 45-byte resume position backed only by fixture stack storage. */
extern "C" __declspec(dllexport) __declspec(naked) void __cdecl HelenSubtitleScaleSite() {
    __asm {
        fld1
        fst dword ptr [esp+4]
        fstp dword ptr [esp]
        sub esp, 20
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        fld dword ptr [esp+20]
        add esp, 84
        ret
    }
}
/** @brief Provides the bounded scratch frame consumed by the unchanged pack blob, returning its first scale store. */
extern "C" __declspec(naked) float __cdecl HelenSubtitleScaleValue() {
    __asm {
        sub esp, 64
        xor eax, eax
        xorps xmm1, xmm1
        mov dword ptr [esp+44], 0
        jmp HelenSubtitleScaleSite
    }
}
