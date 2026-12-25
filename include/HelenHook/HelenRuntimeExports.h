#pragma once

#include <Windows.h>

/**
 * @brief Initializes the Helen runtime services for the current game process.
 *
 * The runtime uses this entry point to resolve the active `helengamehook` layout, load the
 * matching pack, install declared hooks, and activate runtime services. The function is
 * idempotent and returns success when initialization already completed earlier in the process.
 *
 * @return TRUE when the Helen runtime is ready for use; otherwise FALSE.
 */
extern "C" __declspec(dllimport) BOOL __stdcall HelenInitialize();

#if defined(HELEN_ENABLE_SCRIPT_STARTUP)
/** @brief Arms loader-free executable-entry initialization for an explicitly opted-in static proxy load. */
extern "C" __declspec(dllimport) BOOL __stdcall HelenArmEntryBootstrap(const void* reserved);
/** @brief Queries the terminal entry-bootstrap result; never launches, retries or waits for initialization. */
extern "C" __declspec(dllimport) BOOL __stdcall HelenEntryBootstrapSucceeded();
#if defined(HELEN_CITY_DIRECT_INPUT)
/** @brief Bind the City subtitle wrappers once the game's first DirectInput8Create has been reached. */
extern "C" __declspec(dllimport) BOOL __stdcall HelenInitializeCitySubtitles() noexcept;
#endif
#endif

#if defined(HELEN_ENABLE_STARTUP_HOOKS)
/** @brief Opt-in proxy attach handshake; late calls cannot open an installation window. */
extern "C" __declspec(dllimport) BOOL __stdcall HelenInitializeAtStartup(HMODULE proxy);
#endif

/**
 * @brief Requests Helen runtime shutdown for the current process.
 *
 * The current runtime implementation keeps process-lifetime hooks active after successful
 * initialization, so shutdown is intentionally a no-op beyond recording the request.
 */
extern "C" __declspec(dllimport) void __stdcall HelenShutdown();
