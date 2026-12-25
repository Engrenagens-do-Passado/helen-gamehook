#define DIRECTINPUT_VERSION 0x0800
#include <windows.h>
#include <dinput.h>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include "LiveRuntimeChecks.h"
#include "GraphicsRuntimeChecks.h"
#include "RuntimeD3dOwnerChecks.h"
#include "RuntimeGraphicsScene.h"
#include "RuntimeGraphicsDisplay.h"
#include "RuntimeGraphicsMenuChecks.h"

/** @brief Executes the owned retail-compatible subtitle splice against a scratch stack frame. */
extern "C" float __cdecl HelenSubtitleScaleValue();

/** @brief Patchable x86 fixture; the real pack hook replaces this literal with a load from its runtime slot. */
extern "C" __declspec(dllexport) __declspec(naked) float __cdecl HelenScriptScaleProbe() {
    __asm {
        fld1
        ret
        nop
        nop
    }
}

/** @brief Neutral x86 vtable diversion site: a shared pack patch replaces only the EDX method lookup before the original tail jump. */
extern "C" __declspec(dllexport) __declspec(naked) void __fastcall HelenMenuCallProbe(void*, void*, void*, const char*, const void*, unsigned) {
    __asm {
        mov edx, [ecx]
        mov edx, [edx+4]
        jmp edx
    }
}
#pragma comment(linker, "/EXPORT:HelenMenuCallProbe=@HelenMenuCallProbe@24")

/** @brief Fixture-owned refresh branch installed at startup; the full graphics mode invokes it through an anchored native resize. */
extern "C" __declspec(dllexport) __declspec(naked) int __cdecl HelenGraphicsRefreshProbe() {
    __asm {
        test eax, eax
        _emit 0x0f
        _emit 0x84
        _emit 0x06
        _emit 0x00
        _emit 0x00
        _emit 0x00
        mov eax, 1
        ret
        mov eax, 2
        ret
    }
}

/** @brief Real runtime export, linked from the opt-in game DLL rather than the bootstrap test fixture. */
extern "C" __declspec(dllimport) BOOL __stdcall HelenEntryBootstrapSucceeded();
/** @brief Retains a real dinput8 import so Windows executes the actual proxy's static process-attach path. */
decltype(&DirectInput8Create) volatile ProxyImport = &DirectInput8Create;
/** @brief Reads the real runtime's completion state during the host CRT's initialization phase. */
const BOOL RuntimeReadyBeforeMain = HelenEntryBootstrapSucceeded();
/** @brief Samples the actual patched native slot during host CRT initialization, before any main-thread live event can run. */
const float InitialScaleBeforeMain = HelenScriptScaleProbe();
/** @brief Captures refresh installation before host CRT completion without calling a fixture native entry. */
const bool GraphicsPatchedBeforeMain = *reinterpret_cast<const unsigned char*>(&HelenGraphicsRefreshProbe)==0xE9;

/** @brief Verifies actual proxy-to-runtime entry startup without launching Batman or enabling a game pack. */
int main(int count, char** arguments) {
    SetErrorMode(0x8003);
    if (count==2 && std::strcmp(arguments[1],"--combined-success")==0) {
        try {
            if (!RuntimeReadyBeforeMain || !GraphicsPatchedBeforeMain) { throw std::runtime_error("Combined runtime startup failed"); }
            std::array<wchar_t,32768> path{};
            const DWORD length=GetModuleFileNameW(nullptr,path.data(),static_cast<DWORD>(path.size()));
            if (!length || length>=path.size()) { throw std::runtime_error("Combined fixture image path unavailable"); }
            RuntimeGraphicsMenuChecks::RunCombined(std::filesystem::path(path.data()).parent_path().parent_path());
            std::puts("{\"suite\":\"NormalCombinedApply\",\"outcome\":\"Pass\",\"exchanges\":55}"); return 0;
        } catch (const std::exception& error) { std::fprintf(stderr,"%s\n",error.what()); return 1; }
    }
    if (count==2 && std::strcmp(arguments[1],"--subtitle-probe-test")==0) {
        if (HelenSubtitleScaleValue()!=1.0f) { std::fputs("Unpatched subtitle probe failed\n",stderr); return 1; }
        std::puts("SUBTITLE_PROBE_PASS"); return 0;
    }
    if (count==4 && std::strcmp(arguments[1],"--describe-graphics")==0) {
        try {
            RuntimeGraphicsScene::Describe(arguments[2],std::filesystem::absolute(arguments[3]),RuntimeGraphicsDisplay::Describe(arguments[2]));
            std::puts("NORMAL_GRAPHICS_DESCRIPTOR_PASS"); return 0;
        } catch (const std::exception& error) { std::fprintf(stderr,"%s\n",error.what()); return 1; }
    }
    if (count==2 && (std::strcmp(arguments[1],"--graphics-success")==0 || std::strcmp(arguments[1],"--fullscreen-success")==0)) {
        try {
            const bool fullscreen=std::strcmp(arguments[1],"--fullscreen-success")==0;
            if (!RuntimeReadyBeforeMain || !HelenEntryBootstrapSucceeded() || !GraphicsPatchedBeforeMain) { throw std::runtime_error("Full graphics runtime was not initialized before main"); }
            std::array<wchar_t,32768> executable{};
            const DWORD length=GetModuleFileNameW(nullptr,executable.data(),static_cast<DWORD>(executable.size()));
            if (!length || length>=executable.size()) { throw std::runtime_error("Full graphics fixture executable unavailable"); }
            RuntimeGraphicsMenuChecks::Run(std::filesystem::path(executable.data()).parent_path().parent_path(),fullscreen);
            std::puts(fullscreen ? "{\"suite\":\"NormalFullscreenApply\",\"outcome\":\"Pass\",\"exchanges\":2}" :
                "{\"suite\":\"NormalGraphicsApply\",\"outcome\":\"Pass\",\"exchanges\":24}"); return 0;
        } catch (const std::exception& error) { std::fprintf(stderr,"%s\n",error.what()); return 1; }
    }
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
    const bool persistentOnly = count == 2 && std::strcmp(arguments[1], "--expect-persistent-only") == 0;
    const bool missingSaved = count == 2 && std::strcmp(arguments[1], "--expect-missing-saved") == 0;
    const bool multipleMenus = count == 2 && std::strcmp(arguments[1], "--expect-multiple-menus") == 0;
    const bool graphicsRequest = count == 2 && std::strcmp(arguments[1], "--expect-graphics-request") == 0;
    const bool graphicsStartup = graphicsRequest || (count == 2 && std::strcmp(arguments[1], "--expect-graphics-startup") == 0);
    const bool inlineMenu = multipleMenus || (count == 2 && std::strcmp(arguments[1], "--expect-inline-menu") == 0);
    const bool expectLive = graphicsStartup || persistentOnly || missingSaved || inlineMenu || (count == 2 && std::strcmp(arguments[1], "--expect-live") == 0);
    if (GraphicsPatchedBeforeMain != graphicsStartup) {
        std::fputs("REAL_RUNTIME_GRAPHICS_STARTUP_FAILURE: refresh patch publication mismatch\n",stderr);
        return 1;
    }
    if (expectRejection) {
        const unsigned char originalMenu[]{0x8B, 0x11, 0x8B, 0x52, 0x04, 0xFF, 0xE2};
        if (std::memcmp(reinterpret_cast<const void*>(&HelenMenuCallProbe), originalMenu, sizeof(originalMenu)) != 0) {
            std::fputs("REAL_RUNTIME_BOOTSTRAP_FAILURE: rejected activation changed the menu call site\n", stderr);
            return 1;
        }
        try { LiveRuntimeChecks::RequireUnavailable(); }
        catch (const std::exception& error) { std::fprintf(stderr, "REAL_RUNTIME_LIVE_FAILURE: %s\n", error.what()); return 1; }
    }
    if (expectLive) {
        const float expectedInitial = missingSaved ? 4.0f : 2.0f;
        if (InitialScaleBeforeMain != expectedInitial) {
            std::fputs("REAL_RUNTIME_INITIALIZATION_FAILURE: saved scalar was not initialized before host CRT\n", stderr);
            return 1;
        }
        const std::filesystem::path font = std::filesystem::path(hostPath).parent_path().parent_path() / "font.ini";
        std::ifstream stream(font, std::ios::binary);
        const std::string initialBytes((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
        if (!stream || initialBytes != (missingSaved ? "[HUD]\r\nOther=7\r\n" : "[HUD]\r\nFont=7\r\n")) {
            std::fputs("REAL_RUNTIME_INITIALIZATION_FAILURE: startup changed original INI bytes\n", stderr);
            return 1;
        }
        stream.close();
        try {
            if (graphicsStartup) { RuntimeD3dOwnerChecks::Run(); }
            LiveRuntimeChecks::Run(&HelenScriptScaleProbe, !persistentOnly, multipleMenus, inlineMenu ? &HelenMenuCallProbe : nullptr);
            if (graphicsRequest) { GraphicsRuntimeChecks::Run(); }
        }
        catch (const std::exception& error) { std::fprintf(stderr, "REAL_RUNTIME_LIVE_FAILURE: %s\n", error.what()); return 1; }
    }
    const bool expectScript = expectLive || (count == 2 && std::strcmp(arguments[1], "--expect-script") == 0);
    const float scale = HelenScriptScaleProbe();
    if (scale != (expectScript ? 4.0f : 1.0f)) {
        std::fprintf(stderr, "REAL_RUNTIME_SCRIPT_FAILURE: expected %g, actual hook returned %g\n", expectScript ? 4.0 : 1.0, static_cast<double>(scale));
        return 1;
    }
    std::puts(graphicsRequest ? "{\"suite\":\"RealRuntimeLive\",\"outcome\":\"Pass\",\"beforeHostCrt\":true,\"hookScale\":4,\"graphicsRequestRejected\":true}"
        : expectLive ? "{\"suite\":\"RealRuntimeLive\",\"outcome\":\"Pass\",\"beforeHostCrt\":true,\"hookScale\":4}"
        : expectRejection
        ? "{\"suite\":\"RealRuntimeScriptRejection\",\"outcome\":\"Pass\",\"hookUnpublished\":true}"
        : "{\"suite\":\"RealRuntimeEntryBootstrap\",\"outcome\":\"Pass\",\"beforeHostCrt\":true}");
    return 0;
}
