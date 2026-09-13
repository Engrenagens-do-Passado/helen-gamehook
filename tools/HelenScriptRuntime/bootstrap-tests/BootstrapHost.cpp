#include <windows.h>
#include <cstdio>

/** @brief Static import ensures Windows loads the test DLL before calling this executable's entry point. */
extern "C" __declspec(dllimport) int __cdecl HelenQueryEntryBootstrap();
/** @brief Captures state during real executable CRT initialization, earlier than main. */
const int ReadyBeforeMain = HelenQueryEntryBootstrap();

/** @brief Requires loader-safe initialization before host CRT initialization and rejects deferred/background races. */
int main() {
    SetErrorMode(0x8003);
    if (ReadyBeforeMain != 1 || HelenQueryEntryBootstrap() != 1) {
        std::fputs("ENTRY_BOOTSTRAP_FAILURE: loader-safe initialization did not finish before executable CRT startup\n", stderr);
        return 1;
    }
    std::puts("{\"suite\":\"EntryPointBootstrap\",\"outcome\":\"Pass\",\"beforeHostCrt\":true,\"loaderReleased\":true}");
    return 0;
}
