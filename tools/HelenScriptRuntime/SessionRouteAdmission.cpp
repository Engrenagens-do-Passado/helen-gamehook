#include "SessionRouteAdmission.h"
#include <HelenHook/LoadedBuildPack.h>
#include <HelenHook/FileWriteRouteResolver.h>
#include <HelenHook/FileWriteRoutingService.h>
#include <stdexcept>

namespace helen::script {
std::filesystem::path SessionRouteAdmission::Require(const LoadedBuildPack& pack,const LiveIniGrant& grant,
    const FileWriteRouteResolver& resolver,FileWriteRoutingService& routing) {
    std::vector<FileWriteRouteDefinition> declarations;
    for (const FileWriteRouteDefinition& declaration : pack.Build.FileWriteRoutes) {
        if (declaration.Id == grant.Route) { declarations.push_back(declaration); }
    }
    if (declarations.size() != 1 || declarations[0].WritePolicy != FileWritePolicy::Redirect ||
        declarations[0].ReadPolicy != FileReadPolicy::Redirected) {
        throw std::invalid_argument("Live INI grant requires exactly one own-pack redirected read/write route");
    }
    std::vector<FileWriteRoute> resolved;
    std::string failure;
    if (!resolver.TryResolve(declarations,resolved,failure) || resolved.size() != 1) {
        throw std::invalid_argument("Live INI grant route resolution failed: " + failure);
    }
    std::size_t matches = 0;
    for (const auto& active : routing.GetRouteDiagnostics()) {
        if (active.Id == grant.Route) {
            if (active.WritePolicy != FileWritePolicy::Redirect || active.ReadPolicy != FileReadPolicy::Redirected ||
                !std::filesystem::equivalent(active.OriginalPath,resolved[0].OriginalPath)) {
                throw std::invalid_argument("Active live INI route differs from its own-pack declaration");
            }
            ++matches;
        }
    }
    if (matches != 1) { throw std::invalid_argument("Approved live INI route is not uniquely active"); }
    return resolved[0].OriginalPath;
}
}
