#include "PersistentSettingAdmission.h"
#include "PersistentKeyClaim.h"
#include "PersistentRecoveryRecord.h"
#include <HelenHook/FileWriteRouteResolver.h>
#include <stdexcept>
#include <system_error>

namespace helen::script {
std::vector<std::filesystem::path> PersistentSettingAdmission::Resolve(const PersistentIniSettingDefinition& definition,
    const FileWriteRouteResolver& resolver) {
    if (definition.Paths.empty() || definition.Paths.size() > 8) {
        throw std::invalid_argument("Persistent admission requires 1..8 candidates");
    }
    std::vector<std::filesystem::path> paths;
    for (const std::filesystem::path& relative : definition.Paths) {
        const std::filesystem::path path = resolver.ResolvePath(definition.Root, relative);
        RequirePhysicalPath(path);
        PersistentRecoveryRecord::RequireAbsent(path);
        paths.push_back(path);
    }
    return paths;
}
void PersistentSettingAdmission::ValidateClaims(std::span<const LoadedBuildPack> packs,
    const FileWriteRouteResolver& resolver) {
    std::vector<PersistentKeyClaim> claims;
    for (const LoadedBuildPack& pack : packs) {
        for (const PersistentIniSettingDefinition& definition : pack.Build.PersistentIniSettings) {
            for (const std::filesystem::path& path : Resolve(definition, resolver)) {
                for (const PersistentKeyClaim& claim : claims) {
                    if (CompareStringOrdinal(path.c_str(), -1, claim.Path.c_str(), -1, TRUE) == CSTR_EQUAL &&
                        _stricmp(definition.Section.c_str(), claim.Section.c_str()) == 0 &&
                        _stricmp(definition.Key.c_str(), claim.Key.c_str()) == 0) {
                        throw std::invalid_argument("Active packs contain competing resolved persistent key claims");
                    }
                }
                claims.push_back({path, definition.Section, definition.Key});
            }
        }
    }
}
void PersistentSettingAdmission::RequirePhysicalPath(const std::filesystem::path& path) {
    if (path.root_name().native().size() != 2) { throw std::invalid_argument("Persistent admission requires a local drive path"); }
    const NativeFileApi& native = NativeFileApi::Get();
    std::vector<NativeFileHandle> pinned;
    std::filesystem::path current = path.root_path();
    std::vector<std::filesystem::path> components{current};
    for (const std::filesystem::path& part : path.relative_path()) {
        current /= part;
        components.push_back(current);
    }
    for (std::size_t index = 0; index < components.size(); ++index) {
        const std::filesystem::path expected = std::filesystem::path(components[index]).make_preferred();
        NativeFileHandle handle(native.Open(expected.c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ, nullptr,
            OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr), native);
        if (handle.Get() == INVALID_HANDLE_VALUE) {
            const DWORD error = GetLastError();
            if (index != 0 && (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND)) { return; }
            throw std::system_error(error, std::system_category(), "Inspect persistent candidate ancestry");
        }
        BY_HANDLE_FILE_INFORMATION info{};
        if (!native.Info(handle.Get(), &info)) { throw std::system_error(GetLastError(), std::system_category(), "Inspect persistent candidate identity"); }
        const bool directory = index + 1 != components.size();
        if ((info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) ||
            ((info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) != directory || (!directory && info.nNumberOfLinks != 1)) {
            throw std::invalid_argument("Persistent candidate requires ordinary directories and a single-link file");
        }
        const DWORD length = native.FinalPath(handle.Get(), nullptr, 0, FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
        if (length == 0 || length > 32768) { throw std::runtime_error("Persistent canonical path length unavailable"); }
        std::wstring actual(length, L'\0');
        const DWORD written = native.FinalPath(handle.Get(), actual.data(), length, FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
        if (written == 0 || written >= length) { throw std::runtime_error("Persistent canonical path changed during admission"); }
        actual.resize(written);
        const std::wstring canonical = L"\\\\?\\" + expected.native();
        if (CompareStringOrdinal(actual.c_str(), -1, canonical.c_str(), -1, TRUE) != CSTR_EQUAL) {
            throw std::invalid_argument("Persistent candidate uses a physical or short-name path alias");
        }
        pinned.push_back(std::move(handle));
    }
}
}
