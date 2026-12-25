#include <HelenHook/SessionIniOverlay.h>
#include <HelenHook/StagedFileCopy.h>
#include <fstream>
#include <array>
#include <stdexcept>

namespace helen {
SessionIniOverlay::SessionIniOverlay(FileWriteRoutingService& routing, std::filesystem::path original)
    : Routing(routing), Original(std::move(original)) {
    if (Original.empty()) { throw std::invalid_argument("Session INI requires an original route anchor"); }
}
std::filesystem::path SessionIniOverlay::RequirePath() const {
    std::filesystem::path selected;
    for (const FileWriteRoutingService::RouteDiagnostics& route : Routing.GetRouteDiagnostics()) {
        if (std::filesystem::equivalent(route.OriginalPath, Original)) {
            if (!selected.empty() || route.WritePolicy != FileWritePolicy::Redirect || route.ReadPolicy != FileReadPolicy::Redirected ||
                route.OverlayPath.empty() || !std::filesystem::is_regular_file(route.OverlayPath) ||
                std::filesystem::equivalent(Original, route.OverlayPath)) {
                throw std::runtime_error("Session requires exactly one distinct redirected-read/write overlay");
            }
            selected = route.OverlayPath;
        }
    }
    if (selected.empty()) { throw std::runtime_error("Active session route unavailable"); }
    return selected;
}
void SessionIniOverlay::ValidateBatch(std::span<const IniValueEdit> edits) {
    if (edits.size() > 64) { throw std::invalid_argument("Session INI batch exceeds its edit budget"); }
    for (std::size_t index = 0; index < edits.size(); ++index) {
        for (std::size_t earlier = 0; earlier < index; ++earlier) {
            if (_wcsicmp(edits[index].Section.c_str(), edits[earlier].Section.c_str()) == 0 &&
                _wcsicmp(edits[index].Key.c_str(), edits[earlier].Key.c_str()) == 0) {
                throw std::invalid_argument("Session INI batch contains a duplicate target");
            }
        }
    }
}
std::wstring SessionIniOverlay::ReadValue(const std::filesystem::path& path, const IniValueEdit& edit) {
    wchar_t value[128];
    const DWORD count = GetPrivateProfileStringW(edit.Section.c_str(), edit.Key.c_str(), L"", value, 128, path.c_str());
    if (count == 0 || count >= 127) { throw std::runtime_error("Required session INI key missing or truncated"); }
    return value;
}
void SessionIniOverlay::Stage(std::span<const IniValueEdit> edits) const {
    ValidateBatch(edits);
    if (edits.empty()) { return; }
    Stage(edits, Capture());
}
SessionIniSnapshot SessionIniOverlay::Capture() const {
    const std::filesystem::path overlay = RequirePath();
    const std::string originalBefore = ReadBytes(Original);
    const std::string overlayBefore = ReadBytes(overlay);
    if (ReadBytes(Original) != originalBefore) { throw std::runtime_error("Original INI changed during snapshot capture"); }
    return SessionIniSnapshot(*this, originalBefore, overlayBefore);
}
void SessionIniOverlay::VerifyOriginal(const SessionIniSnapshot& snapshot) const {
    if (&snapshot.Owner != this) { throw std::invalid_argument("Original INI snapshot belongs to another publisher"); }
    if (ReadBytes(Original) != snapshot.OriginalBytes) { throw std::runtime_error("Protected original INI changed since preflight"); }
}
void SessionIniOverlay::Stage(std::span<const IniValueEdit> edits, const SessionIniSnapshot& snapshot) const {
    ValidateBatch(edits);
    if (&snapshot.Owner != this) { throw std::invalid_argument("Session INI snapshot belongs to another publisher"); }
    const std::filesystem::path overlay = RequirePath();
    const std::string& originalBefore = snapshot.OriginalBytes;
    const std::string& overlayBefore = snapshot.OverlayBytes;
    if (ReadBytes(Original) != originalBefore || ReadBytes(overlay) != overlayBefore) {
        throw std::runtime_error("Session INI snapshot is stale; no edit was staged");
    }
    if (edits.empty()) { return; }
    StagedFileCopy staged(overlay);
    if (ReadBytes(staged.GetPath()) != overlayBefore) { throw std::runtime_error("Session overlay changed during staging capture"); }
    for (const IniValueEdit& edit : edits) { (void)ReadValue(staged.GetPath(), edit); }
    for (const IniValueEdit& edit : edits) {
        if (!WritePrivateProfileStringW(edit.Section.c_str(), edit.Key.c_str(), edit.Value.c_str(), staged.GetPath().c_str())) {
            throw std::runtime_error("Private session INI staging failed");
        }
    }
    // Cache-flush return is deliberately not a write-success Boolean; validate closed file contents below.
    (void)WritePrivateProfileStringW(nullptr, nullptr, nullptr, staged.GetPath().c_str());
    for (const IniValueEdit& edit : edits) {
        if (ReadValue(staged.GetPath(), edit) != edit.Value) { throw std::runtime_error("Private session INI verification failed"); }
    }
    const std::string target = ReadBytes(staged.GetPath());
    if (ReadBytes(Original) != originalBefore || ReadBytes(overlay) != overlayBefore) {
        throw std::runtime_error("Original or session INI changed before publication");
    }
    if (!Routing.PublishSessionReplacement(Original, overlayBefore, staged.GetPath())) {
        throw std::runtime_error("Session overlay publication refused: " + std::to_string(GetLastError()));
    }
    if (ReadBytes(overlay) != target || ReadBytes(Original) != originalBefore) {
        throw std::runtime_error("Published session or original bytes failed verification");
    }
    staged.Close();
}
std::string SessionIniOverlay::ReadBytes(const std::filesystem::path& path) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) { throw std::runtime_error("Session integrity file open failed"); }
    std::string bytes;
    std::array<char, 4096> buffer;
    while (stream) {
        stream.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
        const std::streamsize count = stream.gcount();
        if (count < 0 || stream.bad() || (!stream && !stream.eof())) {
            throw std::runtime_error("Session integrity file read failed");
        }
        if (static_cast<std::size_t>(count) > MaximumFileBytes - bytes.size()) {
            throw std::length_error("Session INI exceeds its native file byte budget");
        }
        bytes.append(buffer.data(), static_cast<std::size_t>(count));
    }
    return bytes;
}
}
