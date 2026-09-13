#include <windows.h>
#include <array>
#include <cstdio>
#include <cstring>

/** @brief Requires a late LoadLibrary to leave the running executable's entry bytes untouched and never initialize. */
int wmain(int count, wchar_t** arguments) {
    SetErrorMode(0x8003);
    if (count != 2) { return 2; }
    const auto* base = reinterpret_cast<const unsigned char*>(GetModuleHandleW(nullptr));
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(base + dos->e_lfanew);
    const unsigned char* entry = base + nt->OptionalHeader.AddressOfEntryPoint;
    std::array<unsigned char, 5> before{};
    std::memcpy(before.data(), entry, before.size());
    const HMODULE fixture = LoadLibraryExW(arguments[1], nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!fixture) { std::fprintf(stderr, "Dynamic fixture load failed: %lu\n", GetLastError()); return 1; }
    using Query = int (__cdecl*)();
    const Query query = reinterpret_cast<Query>(GetProcAddress(fixture, "HelenQueryEntryBootstrap"));
    const bool refused = query && query() == 0 && std::memcmp(before.data(), entry, before.size()) == 0;
    const bool unloaded = FreeLibrary(fixture) != FALSE;
    if (!refused || !unloaded) { std::fputs("Late bootstrap changed entry or initialized\n", stderr); return 1; }
    std::puts("{\"suite\":\"DynamicEntryBootstrapRefusal\",\"outcome\":\"Pass\"}");
    return 0;
}
