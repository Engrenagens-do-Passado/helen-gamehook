#include "X86GraphicsTransactionFactory.h"
#include "OwnedX86GraphicsTransaction.h"
#include "SessionRouteAdmission.h"
#include "ScriptAssetReader.h"
#include "LiveProfileReader.h"
#include <HelenHook/LoadedBuildPack.h>
#include <HelenHook/JsonParser.h>
#include <stdexcept>

namespace helen::script {
X86GraphicsTransactionFactory::X86GraphicsTransactionFactory(const FileWriteRouteResolver& resolver,FileWriteRoutingService& routing)
    : Resolver(resolver), Routing(routing) {}
std::filesystem::path X86GraphicsTransactionFactory::RecipeDirectory(const LoadedBuildPack& pack,const LiveOwnerGrant& grant) {
    if (pack.Pack.Id.empty() || pack.Build.Id.empty() || !pack.PackDirectory.is_absolute() ||
        pack.PackDirectory != pack.PackDirectory.lexically_normal() ||
        pack.BuildDirectory != pack.PackDirectory / "builds" / pack.Build.Id) {
        throw std::invalid_argument("Graphics factory requires the requesting pack's exact build directory");
    }
    LiveProfileReader::RelativePath(pack.Build.Id);
    const auto directory = pack.BuildDirectory / "recipes" / grant.Recipe;
    if (directory != directory.lexically_normal()) { throw std::invalid_argument("Graphics recipe directory is not normalized"); }
    return directory;
}
std::unique_ptr<ApprovedOwnerTransaction> X86GraphicsTransactionFactory::Create(const LoadedBuildPack& pack,const LiveOwnerGrant& grant,
    NativeEventMailbox& mailbox) {
    if (Sealed) { throw std::logic_error("Graphics factory is sealed after startup transfer"); }
    const auto directory = RecipeDirectory(pack,grant);
    const auto assets = GraphicsRecipeAssets::Parse(ScriptAssetReader::Read(directory / "graphics-recipe.json",16384),directory);
    const auto fields = JsonParser::Parse(assets.Require("configFields"));
    if (!fields) { throw std::invalid_argument("Graphics recipe has invalid config authority"); }
    const LiveIniGrant config(*fields);
    const auto original = SessionRouteAdmission::Require(pack,config,Resolver,Routing);
    if (Startup) { throw std::invalid_argument("A native graphics runtime requires one exclusive recipe owner"); }
    auto startup = std::make_unique<X86RefreshStartupPlan>(pack.Build.Match,X86RefreshDefinition::Parse(assets.Require("refresh")));
    auto transaction = std::make_unique<OwnedX86GraphicsTransaction>(assets,Routing,original);
    auto registration = ApprovedOwnerTransaction::CreateCatalogReadable(pack.Pack.Id,pack.Build.Id,grant.Recipe,mailbox,std::move(transaction));
    registration->EnableMessageDispatch();
    Startup=std::move(startup);
    return registration;
}
std::unique_ptr<X86RefreshStartupPlan> X86GraphicsTransactionFactory::TakeStartup() {
    if (Sealed) { throw std::logic_error("Graphics startup ownership was already transferred"); }
    Sealed=true;
    return std::move(Startup);
}
}
