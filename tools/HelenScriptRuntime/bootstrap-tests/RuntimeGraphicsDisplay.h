#pragma once
#include <filesystem>
#include <map>
#include <string>
#include <windows.h>

/** @brief Owns a hidden native display scene for the normal runtime; it never installs or substitutes D3D hooks. */
class RuntimeGraphicsDisplay final {
public:
    /** @brief Marks a fixture-owned draw pending so Apply must reach its rendering barrier before querying idle renderer state. */
    static void QueueDraw();
    /** @brief Completes the fixture's pending draw at the engine rendering barrier, never during a renderer query. */
    static void FinishDraw();
    /** @brief Describes fixed main-image viewport/renderer/code storage without constructing a device or resolving retail addresses. */
    static std::map<std::string,std::string> Describe(const std::filesystem::path& definitions);
    /** @brief Retains window and device through the supplied owner-thread menu exercise, then releases all borrowed scene pointers. */
    static void Run(void (&exercise)());
    /** @brief Independently checks the real driver backbuffer dimensions and swap-chain presentation interval. */
    static void Verify(unsigned width,unsigned height,bool vsync,bool fullscreen=false);
    /** @brief Selects the current desktop dimensions only when the actual adapter advertises them for exclusive mode. */
    static SIZE FullscreenSize();
};
