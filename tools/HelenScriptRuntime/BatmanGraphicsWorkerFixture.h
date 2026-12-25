#pragma once
#include <filesystem>
#include <map>
#include <string>

namespace helen::script {
/** @brief Exercises Batman's complete declarative settings schema through a restricted worker and fixture-owned native engine storage. */
class BatmanGraphicsWorkerFixture final {
public:
    /** @brief Reuses the enclosing hidden display, retains original INI bytes, and restores every tested setting before returning. */
    static void Run(const std::filesystem::path& parent,const std::filesystem::path& definitions,
        const std::map<std::string,std::string>& displayAssets);
};
}
