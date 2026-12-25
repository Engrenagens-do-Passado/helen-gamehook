#include "GraphicsRecipeAssets.h"
#include "LiveProfileReader.h"
#include "ScriptAssetReader.h"
#include <HelenHook/JsonParser.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace helen::script {
GraphicsRecipeAssets GraphicsRecipeAssets::Parse(std::string_view json,const std::filesystem::path& directory) {
    if (json.empty() || json.size() > 16384 || !directory.is_absolute() || directory != directory.lexically_normal()) {
        throw std::invalid_argument("Graphics recipe requires bounded data and a normalized absolute asset directory");
    }
    const auto root = JsonParser::Parse(json);
    if (!root) { throw std::invalid_argument("Graphics recipe is not valid JSON"); }
    LiveProfileReader::Object(*root,7);
    if (LiveProfileReader::Text(*root,"kind") != "graphics-session-x86-v1") {
        throw std::invalid_argument("Graphics recipe kind is not supported");
    }
    return GraphicsRecipeAssets(*root,directory);
}
GraphicsRecipeAssets::GraphicsRecipeAssets(const JsonValue& root,const std::filesystem::path& directory)
    : WindowField(static_cast<std::uint32_t>(LiveProfileReader::Integer(root,"windowField",0,63))),
      ControlField(static_cast<std::uint32_t>(LiveProfileReader::Integer(root,"controlField",0,63))),
      MirrorMask(static_cast<std::uint32_t>(LiveProfileReader::Integer(root,"mirrorMask",1,2147483647.0))),
      FormatFields(ReadFields(root,"formatFields",16)), PreflightGuardFields(ReadFields(root,"preflightGuardFields",31)),
      Assets(ReadAssets(root,directory)) {}
std::vector<std::uint32_t> GraphicsRecipeAssets::ReadFields(const JsonValue& root,std::string_view name,std::size_t maximum) {
    const auto& fields = LiveProfileReader::Array(root,name,maximum);
    if (fields.empty()) { throw std::invalid_argument("Graphics composition requires a nonempty field set"); }
    std::vector<std::uint32_t> result;
    for (const auto& field : fields) {
        const auto value = field.AsNumber();
        if (!value || !std::isfinite(*value) || std::trunc(*value) != *value || *value < 0 || *value > 63) {
            throw std::invalid_argument("Graphics composition field identity is invalid");
        }
        const auto id = static_cast<std::uint32_t>(*value);
        if (std::find(result.begin(),result.end(),id) != result.end()) { throw std::invalid_argument("Graphics composition field repeats"); }
        result.push_back(id);
    }
    return result;
}
std::map<std::string,std::string,std::less<>> GraphicsRecipeAssets::ReadAssets(const JsonValue& root,const std::filesystem::path& directory) {
    const auto& declarations = LiveProfileReader::Member(root,"assets");
    const std::array<std::string_view,28> roles{"ownerThread","configFields","transactionPolicy","configAccess","userRoot","configFile",
        "payloadSource","payloadLayout","controlSource","controlLayout","mirrorSource","mirrorLayout","scalar","apply","flush",
        "viewportOwner","viewportPrimaryType","viewportSecondaryType","viewportLayout","viewportObservation","rendererObservation",
        "resize","refresh","formatSource","formatLayout","stateCodec","stateSources","cacheGuards"};
    LiveProfileReader::Object(declarations,roles.size());
    std::map<std::string,std::filesystem::path,std::less<>> paths;
    for (const auto role : roles) {
        const auto path = LiveProfileReader::Text(declarations,role);
        LiveProfileReader::RelativePath(path);
        paths.emplace(role,(directory / path).lexically_normal());
    }
    std::map<std::string,std::string,std::less<>> assets;
    std::size_t total = 0;
    for (const auto& entry : paths) {
        auto content = ScriptAssetReader::Read(entry.second,65536);
        total += content.size();
        if (total > 262144) { throw std::invalid_argument("Graphics recipe exceeds its aggregate asset budget"); }
        assets.emplace(entry.first,std::move(content));
    }
    return assets;
}
const std::string& GraphicsRecipeAssets::Require(std::string_view role) const {
    const auto found = Assets.find(role);
    if (found == Assets.end()) { throw std::invalid_argument("Graphics recipe has no such native role"); }
    return found->second;
}
}
