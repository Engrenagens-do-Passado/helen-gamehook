#pragma once
#include <filesystem>
#include <map>
#include <string>
#include <span>

/** @brief Main-image engine surrogate for normal-DLL tests; owns native storage but never constructs a runtime, worker or hook set. */
class RuntimeGraphicsScene final {
public:
    /** @brief Emits fixture-owned data/code bindings; caller supplies its independently owned renderer/viewport/refresh bindings. */
    static void Describe(const std::filesystem::path& definitions,const std::filesystem::path& output,
        const std::map<std::string,std::string>& displayAssets);
    /** @brief Initializes cache/payload/root state before menu access, retaining strings until explicit shutdown. */
    static void Initialize(const std::filesystem::path& gameRoot,const std::filesystem::path& redirected);
    /** @brief Checks raw engine state independently of returned menu values; the outer runner verifies physical original-file preservation after hooks unload. */
    static void Verify(std::span<const int> rawValues,unsigned expectedApplies);
    /** @brief Releases borrowed root pointers only after all fixture menu operations have ended. */
    static void Close();
};
