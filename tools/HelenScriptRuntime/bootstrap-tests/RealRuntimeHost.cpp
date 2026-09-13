#define DIRECTINPUT_VERSION 0x0800
#include <windows.h>
#include <dinput.h>
#include <cstdio>
#include <cstring>

/** @brief Patchable x86 fixture; the real pack hook replaces this literal with a load from its runtime slot. */
extern "C" __declspec(dllexport) __declspec(naked) float __cdecl HelenScriptScaleProbe() {
    __asm {
        fld1
        ret
        nop
        nop
    }
}

/** @brief Real runtime export, linked from the opt-in game DLL rather than the bootstrap test fixture. */
extern "C" __declspec(dllimport) BOOL __stdcall HelenEntryBootstrapSucceeded();
/** @brief Retains a real dinput8 import so Windows executes the actual proxy's static process-attach path. */
decltype(&DirectInput8Create) volatile ProxyImport = &DirectInput8Create;
/** @brief Reads the real runtime's completion state during the host CRT's initialization phase. */
const BOOL RuntimeReadyBeforeMain = HelenEntryBootstrapSucceeded();

/** @brief Verifies actual proxy-to-runtime entry startup without launching Batman or enabling a game pack. */
int main(int count, char** arguments) {
    SetErrorMode(0x8003);
    // Exercise the ordinary file import surface required by the real runtime, using only this executable.
    wchar_t hostPath[MAX_PATH]{};
    if (!GetModuleFileNameW(nullptr, hostPath, MAX_PATH)) { return 2; }
    HANDLE file = CreateFileW(hostPath, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) { return 2; }
    LARGE_INTEGER size{}, offset{};
    char signature[2]{};
    DWORD read = 0;
    const bool readable = GetFileSizeEx(file, &size) && size.QuadPart > 2 &&
        SetFilePointerEx(file, offset, nullptr, FILE_BEGIN) && ReadFile(file, signature, 2, &read, nullptr) &&
        read == 2 && signature[0] == 'M' && signature[1] == 'Z';
    CloseHandle(file);
    if (!readable) { return 2; }
    const bool expectRejection = count == 2 && std::strcmp(arguments[1], "--expect-rejection") == 0;
    const BOOL expectedReady = expectRejection ? FALSE : TRUE;
    if (!ProxyImport || RuntimeReadyBeforeMain != expectedReady || HelenEntryBootstrapSucceeded() != expectedReady) {
        std::fputs("REAL_RUNTIME_BOOTSTRAP_FAILURE: runtime was not initialized before host CRT\n", stderr);
        return 1;
    }
    const bool expectScript = count == 2 && std::strcmp(arguments[1], "--expect-script") == 0;
    const float scale = HelenScriptScaleProbe();
    if (scale != (expectScript ? 4.0f : 1.0f)) {
        std::fprintf(stderr, "REAL_RUNTIME_SCRIPT_FAILURE: expected %g, actual hook returned %g\n", expectScript ? 4.0 : 1.0, static_cast<double>(scale));
        return 1;
    }
    std::puts(expectRejection
        ? "{\"suite\":\"RealRuntimeScriptRejection\",\"outcome\":\"Pass\",\"hookUnpublished\":true}"
        : "{\"suite\":\"RealRuntimeEntryBootstrap\",\"outcome\":\"Pass\",\"beforeHostCrt\":true}");
    return 0;
}
