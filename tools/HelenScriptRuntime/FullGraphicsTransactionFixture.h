#pragma once
#include "X86DisplayApplication.h"
#include <filesystem>
#include <map>
#include <string>

namespace helen::script {
/** @brief Runs the complete owner transaction against real D3D9 presentation and fixture-owned native cache/settings storage. */
class FullGraphicsTransactionFixture final {
public:
    /** @brief Creates only a fresh repository fixture route; verifies success and sticky post-Apply failure, then restores the enclosing hidden display. */
    static void Run(const X86ViewportBinding& viewport,const X86RendererBinding& renderer,const X86RendererVsync& vsync,
        const X86DisplayApplication& display, std::int32_t& viewportCount, const std::map<std::string,std::string>& displayAssets,
        const std::filesystem::path& definitions);
};
}
