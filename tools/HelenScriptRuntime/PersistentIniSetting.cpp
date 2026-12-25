#include "PersistentIniSetting.h"
#include "ScriptAssetReader.h"
#include "NativeFileApi.h"
#include <HelenHook/IniTextCodec.h>
#include <HelenHook/IniValueEdit.h>
#include <windows.h>
#include <stdexcept>
#include <system_error>

namespace helen::script {
PersistentIniSetting::PersistentIniSetting(std::vector<std::filesystem::path> paths, std::string section, std::string key)
    : Paths(std::move(paths)), Section(std::move(section)), Key(std::move(key)) {
    IniValueEdit::ValidateName(std::wstring(Section.begin(), Section.end()));
    IniValueEdit::ValidateName(std::wstring(Key.begin(), Key.end()));
    if (Paths.empty() || Paths.size() > 8) { throw std::invalid_argument("Persistent setting requires 1..8 native candidates"); }
    for (std::size_t index = 0; index < Paths.size(); ++index) {
        const auto& path = Paths[index];
        if (!path.is_absolute() || path != path.lexically_normal() || path.root_name().wstring().size() != 2 ||
            path.native().find(L':', 2) != std::wstring::npos) { throw std::invalid_argument("Persistent candidate is not a normalized local file"); }
        for (std::size_t earlier = 0; earlier < index; ++earlier) {
            if (_wcsicmp(path.c_str(), Paths[earlier].c_str()) == 0) { throw std::invalid_argument("Persistent candidates contain a duplicate path"); }
        }
    }
}
PersistentIniSnapshot PersistentIniSetting::Capture() const {
    std::optional<std::filesystem::path> fallback;
    std::optional<FileContentSnapshot> fallbackFile;
    for (const auto& path : Paths) {
        const DWORD attributes = NativeFileApi::Get().Attributes(path.c_str());
        if (attributes == INVALID_FILE_ATTRIBUTES) {
            const DWORD error = GetLastError();
            if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND) { continue; }
            throw std::system_error(error, std::system_category(), "Inspect persistent INI candidate");
        }
        FileContentSnapshot file = ScriptAssetReader::ReadConfigurationSnapshot(path);
        const auto document = IniTextCodec::Decode(file.Bytes);
        if (!document) { throw std::runtime_error("Persistent INI candidate has invalid encoding"); }
        const auto value = IniTextCodec::ReadValue(document->Lines, Section, Key);
        if (value.has_value()) { return PersistentIniSnapshot(*this, path, std::move(file), value); }
        fallback = path;
        fallbackFile.emplace(std::move(file));
    }
    if (!fallback) { throw std::runtime_error("No declared persistent INI candidate exists"); }
    return PersistentIniSnapshot(*this, *fallback, std::move(*fallbackFile), std::nullopt);
}
void PersistentIniSetting::RequireCurrent(const PersistentIniSnapshot& snapshot) const {
    if (&snapshot.Owner != this) { throw std::invalid_argument("Persistent INI baseline belongs to another setting"); }
    const auto current = Capture();
    if (current.Path != snapshot.Path || current.Bytes != snapshot.Bytes ||
        current.VolumeSerial != snapshot.VolumeSerial || current.FileIndex != snapshot.FileIndex) {
        throw std::runtime_error("Persistent INI selection, identity or original bytes changed");
    }
}
}
