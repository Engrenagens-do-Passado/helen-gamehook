#pragma once
#include "OwnerTransactionFactory.h"
#include "X86RefreshStartupPlan.h"
#include <filesystem>

namespace helen { class FileWriteRouteResolver; class FileWriteRoutingService; }
namespace helen::script {
/** @brief Constructs an own-build graphics recipe with explicit session-route admission and complete dependency ownership, never starting native mutation. */
class X86GraphicsTransactionFactory final : public OwnerTransactionFactory {
private:
    /** @brief Existing root resolver outlives construction calls and cannot be replaced by pack data. */
    const FileWriteRouteResolver& Resolver;
    /** @brief Existing routing owner must outlive every returned transaction's overlay. */
    FileWriteRoutingService& Routing;
    /** @brief Present only after the sole graphics recipe is admitted; transferred before construction-only resolver lifetime ends. */
    std::unique_ptr<X86RefreshStartupPlan> Startup;
    /** @brief Startup transfer seals construction, preventing registrations from appearing after activation requirements were collected. */
    bool Sealed=false;
public:
    /** @brief Retains required established native file authority without reading assets or changing permissions. */
    X86GraphicsTransactionFactory(const FileWriteRouteResolver& resolver,FileWriteRoutingService& routing);
    /** @brief Reads only builds/<build>/recipes/<grant>/graphics-recipe.json and its confined assets, admits its own active route and transfers ownership. */
    std::unique_ptr<ApprovedOwnerTransaction> Create(const LoadedBuildPack& pack,const LiveOwnerGrant& grant,NativeEventMailbox& mailbox) override;
    /** @brief Transfers optional startup ownership exactly once; absence means no graphics recipe was created by this factory. */
    std::unique_ptr<X86RefreshStartupPlan> TakeStartup();
private:
    /** @brief Rejects absent or foreign build paths before reading a recipe from disk. */
    static std::filesystem::path RecipeDirectory(const LoadedBuildPack& pack,const LiveOwnerGrant& grant);
};
}
