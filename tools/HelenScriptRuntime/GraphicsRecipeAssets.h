#pragma once
#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace helen { class JsonValue; }
namespace helen::script {
/** @brief Owns bounded immutable graphics recipe asset bytes and explicit composition roles; parsing never invokes engine code. */
class GraphicsRecipeAssets final {
public:
    /** @brief Readonly viewport field containing its HWND, validated against the viewport layout during composition. */
    const std::uint32_t WindowField;
    /** @brief Readonly control field required to remain idle during settings application. */
    const std::uint32_t ControlField;
    /** @brief Explicit native renderer mirror mask checked against the payload/mirror layouts during composition. */
    const std::uint32_t MirrorMask;
    /** @brief Nonempty unique engine-format field identities used for sample capability checks. */
    const std::vector<std::uint32_t> FormatFields;
    /** @brief Nonempty unique cache-guard field identities required before staging; remaining guards apply after reload. */
    const std::vector<std::uint32_t> PreflightGuardFields;
private:
    /** @brief Required role-to-owned-content map; no later filesystem lookup can replace an already parsed recipe's assets. */
    const std::map<std::string,std::string,std::less<>> Assets;
public:
    /** @brief Parses an exact recipe and reads only normalized relative ordinary assets within the explicit recipe directory. */
    static GraphicsRecipeAssets Parse(std::string_view json,const std::filesystem::path& directory);
    /** @brief Returns required immutable content; unknown roles throw instead of selecting a default binding. */
    const std::string& Require(std::string_view role) const;
private:
    /** @brief Validates composition numbers before loading required assets; all owned content survives destruction of parser input. */
    GraphicsRecipeAssets(const JsonValue& root,const std::filesystem::path& directory);
    /** @brief Reads a nonempty bounded integer-ID set and rejects duplicate, fractional and out-of-range entries. */
    static std::vector<std::uint32_t> ReadFields(const JsonValue& root,std::string_view name,std::size_t maximum);
    /** @brief Validates the complete fixed role/path schema before reading ordinary files, with a 256 KiB aggregate budget. */
    static std::map<std::string,std::string,std::less<>> ReadAssets(const JsonValue& root,const std::filesystem::path& directory);
};
}
