#pragma once
#include "LiveIniGrant.h"
#include <filesystem>

namespace helen { class LoadedBuildPack; class FileWriteRouteResolver; class FileWriteRoutingService; }
namespace helen::script {
/** @brief Shared own-pack session-route admission for direct INI targets and composed native recipes. */
class SessionRouteAdmission final {
public:
    /** @brief Requires exactly one declared and active redirected read/write route with matching original physical file identity. */
    static std::filesystem::path Require(const LoadedBuildPack& pack,const LiveIniGrant& grant,
        const FileWriteRouteResolver& resolver,FileWriteRoutingService& routing);
};
}
