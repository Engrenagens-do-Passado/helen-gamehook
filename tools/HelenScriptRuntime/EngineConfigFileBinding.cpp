#include "EngineConfigFileBinding.h"
#include "LiveProfileReader.h"
#include <HelenHook/JsonParser.h>
#include <stdexcept>
#include <utility>

namespace helen::script {
void EngineConfigFileBinding::RequireLogicalName(std::wstring_view logicalName) const {
    if (logicalName!=LogicalName) { throw std::runtime_error("Native config key differs from the approved read source"); }
}
EngineConfigFileBinding::EngineConfigFileBinding(std::wstring logicalName, std::filesystem::path relativePath)
    : LogicalName(std::move(logicalName)), RelativePath(std::move(relativePath)) {}
EngineConfigFileBinding EngineConfigFileBinding::Parse(std::string_view json) {
    if (json.empty() || json.size() > 4096) { throw std::invalid_argument("Config file binding exceeds document bound"); }
    const auto root = JsonParser::Parse(json);
    if (!root) { throw std::invalid_argument("Config file binding requires valid JSON"); }
    LiveProfileReader::Object(*root, 2);
    const std::string logical = LiveProfileReader::Text(*root, "logicalName");
    const std::string relative = LiveProfileReader::Text(*root, "relativePath");
    LiveProfileReader::RelativePath(relative);
    return EngineConfigFileBinding(std::wstring(logical.begin(), logical.end()), relative);
}
void EngineConfigFileBinding::Require(const std::wstring& logicalName, const std::filesystem::path& userRoot,
    const std::filesystem::path& original) const {
    if (logicalName != LogicalName || !userRoot.is_absolute() || !original.is_absolute() ||
        userRoot.native().find(L'\0') != std::wstring::npos || original.native().find(L'\0') != std::wstring::npos) {
        throw std::runtime_error("Engine config key or native absolute file mapping differs from approval");
    }
    const std::filesystem::path translated = userRoot / RelativePath;
    if (!std::filesystem::is_directory(userRoot) || !std::filesystem::is_regular_file(translated) ||
        !std::filesystem::is_regular_file(original) || !std::filesystem::equivalent(translated, original)) {
        throw std::runtime_error("Engine config mapping does not identify the protected original file");
    }
}
}
