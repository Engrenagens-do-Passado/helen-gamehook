#include "X86ConfigCacheAccess.h"
#include "LiveProfileReader.h"
#include "X86CountedWideStringBinding.h"
#include "EngineConfigFileBinding.h"
#include <HelenHook/JsonParser.h>
#include <stdexcept>

namespace helen::script {
std::wstring X86ConfigCacheAccess::RequireFile(const X86CountedWideStringBinding& userRoot, const EngineConfigFileBinding& mapping,
    const std::filesystem::path& original) const {
    const std::wstring filename = Filename.Capture();
    const std::wstring root = userRoot.Capture();
    mapping.Require(filename, std::filesystem::path(root), original);
    if (Filename.Capture() != filename || userRoot.Capture() != root) {
        throw std::runtime_error("Engine config location changed during preflight");
    }
    return filename;
}
X86ConfigCacheAccess X86ConfigCacheAccess::Parse(std::string_view json) {
    if (json.empty() || json.size() > 16384) { throw std::invalid_argument("Config access exceeds its document bound"); }
    const auto root = JsonParser::Parse(json);
    if (!root) { throw std::invalid_argument("Config access requires valid JSON"); }
    LiveProfileReader::Object(*root, 7);
    return X86ConfigCacheAccess(*root);
}
X86ConfigCacheAccess::X86ConfigCacheAccess(const JsonValue& root)
    : Filename(MainImageWideStringBinding::Parse(LiveProfileReader::Member(root, "filename"))),
      Reader(MainImageCodeBinding::Parse(LiveProfileReader::Member(root, "getBoolean")),
        MainImageCodeBinding::Parse(LiveProfileReader::Member(root, "getInteger")),
        X86MainImagePointerBinding::Parse(LiveProfileReader::Member(root, "cache")),
        MainImageThreadBinding::Parse(LiveProfileReader::Member(root, "ownerThread"))),
      Reloader(MainImageCodeBinding::Parse(LiveProfileReader::Member(root, "findFile")),
        MainImageCodeBinding::Parse(LiveProfileReader::Member(root, "readFile")),
        X86MainImagePointerBinding::Parse(LiveProfileReader::Member(root, "cache")),
        MainImageThreadBinding::Parse(LiveProfileReader::Member(root, "ownerThread"))) {}
}
