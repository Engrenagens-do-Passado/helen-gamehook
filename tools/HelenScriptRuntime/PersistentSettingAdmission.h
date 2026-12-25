#pragma once
#include <HelenHook/LoadedBuildPack.h>
#include <span>

namespace helen { class FileWriteRouteResolver; }
namespace helen::script {
/** @brief Native admission of persistent candidates and exclusive all-pack key claims; never grants worker IO. */
class PersistentSettingAdmission final {
public:
    /** @brief Resolves all ordered candidates, rejecting physical aliases, unsafe ancestors and pending recovery even for unselected files. */
    static std::vector<std::filesystem::path> Resolve(const PersistentIniSettingDefinition& definition,
        const FileWriteRouteResolver& resolver);
    /** @brief Rejects duplicate resolved file/section/key claims across every active declaration before any worker starts. */
    static void ValidateClaims(std::span<const LoadedBuildPack> packs, const FileWriteRouteResolver& resolver);
private:
    /** @brief Pins existing ordinary ancestors and requires canonical long spelling; a missing suffix grants no creation authority. */
    static void RequirePhysicalPath(const std::filesystem::path& path);
};
}
