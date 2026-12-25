#pragma once
#include "MainImageThreadBinding.h"
#include <windows.h>
#include <string>

namespace helen::script {
/** @brief Test-owned image DWORDs support real engine-thread binding checks without an engine process. */
class EngineThreadFixture final {
public:
    /** @brief Explicit initialized state may be cleared by native fixture callbacks to test call boundaries. */
    inline static DWORD Initialized = 1;
    /** @brief Test entry initializes the recorded owner ID before constructing native bindings. */
    inline static DWORD ThreadId = 0;
    /** @brief Returns exact descriptors for these owned main-image slots without invoking a native operation. */
    static std::string Json() {
        const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
        return "{\"initializedRva\":" + std::to_string(reinterpret_cast<std::uintptr_t>(&Initialized) - base) +
            ",\"threadIdRva\":" + std::to_string(reinterpret_cast<std::uintptr_t>(&ThreadId) - base) + "}";
    }
    /** @brief Uses the production parser for the owned fixture's required thread authority. */
    static MainImageThreadBinding Binding() { return MainImageThreadBinding::Parse(Json()); }
};
}
