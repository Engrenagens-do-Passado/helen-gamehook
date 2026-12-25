#include "X86SessionConfig.h"
#include <stdexcept>

namespace helen::script {
X86SessionConfig::X86SessionConfig(const X86ConfigCacheAccess& access,const X86CountedWideStringBinding& userRoot,
    const EngineConfigFileBinding& mapping,const helen::SessionIniOverlay& overlay)
    : Access(access),UserRoot(userRoot),Mapping(mapping),Overlay(overlay) {}
std::wstring X86SessionConfig::ReadNativeFilename() const {
    const std::wstring filename=Access.Filename.Capture();
    Mapping.RequireLogicalName(filename);
    return filename;
}
SessionConfigSnapshot X86SessionConfig::Capture() const {
    const auto filename=Access.RequireFile(UserRoot,Mapping,Overlay.OriginalPath());
    const auto cache=Access.Reader.CaptureIdentity();
    SessionConfigSnapshot snapshot(*this,Overlay.RequirePath(),filename,Overlay.Capture(),cache);
    Require(snapshot);
    return snapshot;
}
void X86SessionConfig::Require(const SessionConfigSnapshot& snapshot) const {
    if (&snapshot.Binding!=this) { throw std::invalid_argument("Session snapshot belongs to another configuration binding"); }
    Access.Reader.RequireIdentity(snapshot.Cache);
    if (Access.RequireFile(UserRoot,Mapping,Overlay.OriginalPath())!=snapshot.Filename || Overlay.RequirePath()!=snapshot.OverlayPath) {
        throw std::runtime_error("Session config location changed after preflight");
    }
    Overlay.VerifyOriginal(snapshot.Ini);
    Access.Reader.RequireIdentity(snapshot.Cache);
}
void X86SessionConfig::Stage(const SessionConfigSnapshot& snapshot,std::span<const helen::IniValueEdit> edits) const {
    Require(snapshot);
    Overlay.Stage(edits,snapshot.Ini);
    Require(snapshot);
}
void X86SessionConfig::Reload(const SessionConfigSnapshot& snapshot) const {
    Require(snapshot);
    Access.Reloader.Reload(snapshot.Filename);
    Require(snapshot);
}
void X86SessionConfig::VerifySelected(const SessionConfigSnapshot& snapshot,std::span<const IniNumericBinding> fields,
    std::span<const double> values,std::uint32_t selectedMask) const {
    if (fields.empty() || fields.size()>31 || values.size()!=fields.size() ||
        (selectedMask & ~((std::uint32_t{1} << fields.size())-1))!=0) {
        throw std::invalid_argument("Selected cache verification exceeds its field authority");
    }
    std::vector<IniNumericBinding> selected;
    std::vector<std::int32_t> expected;
    for (std::size_t index=0; index<fields.size(); ++index) {
        if ((selectedMask & (std::uint32_t{1} << index))==0) { continue; }
        (void)fields[index].Encode(values[index]);
        selected.push_back(fields[index]);
        expected.push_back(static_cast<std::int32_t>(values[index]));
    }
    Require(snapshot);
    if (!selected.empty() && Access.Reader.ReadFields(selected,snapshot.Filename)!=expected) {
        throw std::runtime_error("Reloaded selected cache values do not match the proposal");
    }
    Require(snapshot);
}
}
